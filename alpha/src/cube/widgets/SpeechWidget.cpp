// SpeechWidget lays out dialog text and choices.
#include "cube/DefaultBlocks.h"
#include "cube/widgets/SpeechWidget.h"
#include "cube/SoundIds.h"
#include "cube/SpeechBubbleFrame.h"
#include "cube/NovaSkin.h"
#include "cube/SpokenTongue.h"
#include <utility>
#include <algorithm>
#include "cube/Creature.h"
#include "cube/GameController.h"
#include "plasma/Engine.h"
#include "plasma/FontEngine.h"
#include "plasma/Node.h"
#include "plasma/ScalableFont.h"
#include "plasma/Transformation.h"
namespace cube {
// The text is uncovered a character per DefaultCharacterTime milliseconds (anonymous: this file's
// own).
namespace {
enum {
    DefaultCharacterTime = 40
};
}

// The widget is 250 x 200 pixels with a 10-pixel border; its text 14 pixels high, stroked 3.
SpeechWidget::SpeechWidget(plasma::Engine *engine, plasma::Node *node, GameController *game)
    : Widget(engine, node),
      m_readTime(0),
      m_dialogIndex(0),
      m_hoveredChoice(0),
      m_creature(0),
      m_characterTime(DefaultCharacterTime),
      m_game(game)
{
    plasma::Matrix<float> identity;
    identity.identity();
    setGeometry(plasma::Vector<2, float>(0.0f, 0.0f), plasma::Vector<2, float>(speech_frame::width, speech_frame::height),
                plasma::Vector<2, float>(10.0f, 10.0f), plasma::Vector<2, float>(230.0f, 180.0f), identity);
    m_font = L"resource1.dat";
    m_textSize = 14;
    m_strokeRadius = 3;
}

// The current dialog's phrases, uncovered with the time read (a voice sound every third character,
// at a pitch of 1 to 1.5); once the dialog is read, the answers in a row under it, the hovered one
// in cyan. The answers start at 15, 75 pixels up from the bottom, 20 apart; the hovered one cyan
// (RGBA).
void SpeechWidget::draw()
{
    if (m_dialogIndex < 0 || m_dialogIndex >= (int)m_dialogs.size())
        return;
    m_textCursor = plasma::Vector<2, int>(0, 0);
    m_charactersShown = 0;
    // The choice dialog sits on one of the skin's windows (NovaSkin.h); the bubbles are drawn by
    // the skin's speech role in place of gui.plx's bubble.
    if (this == m_game->m_dialogWidget) {
        const plasma::Vector<2, float> pivot = m_node->transformation()->m_pivot.value();
        skin::localWindow(m_engine, pivot[0], pivot[1], getContentWidth(), getContentHeight(), 0);
    }
    m_engine->beginTextDrawing(m_node);
    bool noSpace = true;
    // The larger choice dialog has its own text area and input handling.
    const bool bubble=m_choices.empty() && this!=m_game->m_dialogWidget;
    bool pageFull=false;
    spoken_tongue::inPlayersLanguage(m_dialogs[m_dialogIndex]);
    for (std::list<Dialog::Phrase>::iterator phrase = m_dialogs[m_dialogIndex].phrases.begin();
         phrase != m_dialogs[m_dialogIndex].phrases.end(); ++phrase) {
        if (phrase->glued) noSpace = true;
        if (!drawPhrase(phrase->text, phrase->color, noSpace,bubble?&pageFull:nullptr)) {
            if(pageFull) {
                auto &words=m_dialogs[m_dialogIndex].phrases;
                Dialog next;
                next.spoken = true;
                next.phrases.splice(next.phrases.end(),words,phrase,words.end());
                m_dialogs.insert(m_dialogs.begin()+m_dialogIndex+1,std::move(next));
            }
            break;
        }
    }
    // The talking voice is Alpha's: human-voice02 at full volume each time
    // three more characters are uncovered, at a pitch of 1 to 1.5, on every
    // page of the conversation. 2.2.14: 2.2.8 had cut this to one blip at .18
    // on the first page only, so talking sounded silent. Kept from 2.2.8: it
    // belongs to the person spoken with (from their position, panned), so
    // paper, reading and an overheard line still play no voice in the
    // traveler's own head. Alpha's own talk bubbles (the slots before the
    // last, which only a creature the traveler spoke to fills) babble too.
    // The pitch is hashed rather than rand(), so drawing
    // the text never shifts the client's rand() sequence.
    if(m_charactersShown>m_textUncovered && m_textUncovered/3!=m_charactersShown/3 && m_creature &&
       m_creature!=m_game->m_player && (!bubble || this!=m_game->m_speechWidgets.back() ||
       (m_game->m_livingDeliberate && m_game->m_livingSpeaker==m_creature->m_id))) {
        unsigned h=unsigned(static_cast<unsigned long long>(m_creature->m_id))*2654435761u^
                   unsigned(m_dialogIndex)*40503u^unsigned(m_charactersShown/3)*2246822519u;
        h^=h>>15;h*=2654435761u;h^=h>>13;
        const float pitch=1.f+.5f*float(h&1023u)/1023.f;
        m_game->playSound(SoundHumanVoice02,m_creature->m_entityData.position,m_voiceVolume,pitch);
    }
    m_textUncovered = m_charactersShown;
    m_choiceBoxes.clear();
    if (m_readTime >= getDialogDuration() && !m_choices.empty()) {
        // One choice per line, the list ending above the window's lower edge (2.2.8: topic
        // dialogs offer several questions; a single row ran off the window).
        const int lineHeight = (std::max)(18, (int)(m_textSize * 1.5f));
        int y = (int)(getContentHeight() - 30.0f) - lineHeight * ((int)m_choices.size() - 1);
        int x = 15;
        plasma::ScalableFont *font = m_engine->getFontEngine()->getFont(m_font);
        if (font) {
            plasma::Matrix<float> matrix;
            m_engine->getModelViewMatrix(matrix);
            plasma::Vector<2, float> pivot = m_node->transformation()->m_pivot.value();
            for (int i = 0; i < (int)m_choices.size(); i++) {
                std::wstring text = m_choices[i];
                font->renderText(text, (float)x + pivot[0], (float)y + pivot[1], (float)m_textSize,
                                 (float)m_strokeRadius, 0.0f, 0.0f, 0.0f,
                                 plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f).m_elements,
                                 plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 1.0f).m_elements,
                                 plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements, 0, true);
                font->renderText(text, (float)x + pivot[0], (float)y + pivot[1], (float)m_textSize, 0.0f, 0.0f, 0.0f,
                                 0.0f,
                                 (i == m_hoveredChoice ? plasma::Vector<4, float>(1.0f, 0.84f, 0.42f, 1.0f)
                                                       : plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f))
                                     .m_elements,
                                 plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 1.0f).m_elements,
                                 plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements, 0, true);
                plasma::Vector<2, float> minimum;
                plasma::Vector<2, float> maximum;
                font->measure(text, matrix, (float)m_textSize, 0.0f, 0.0f, 0.0f, 0.0f, minimum, maximum, 0, true, -1,
                              false);
                // Hinted text is drawn unscaled at the model-view translation plus (x, y), with
                // the baseline at y; keep the box for pointer hits.
                const float left = matrix.m_elements[12] + (float)x + pivot[0];
                const float base = matrix.m_elements[13] + (float)y + pivot[1];
                m_choiceBoxes.push_back(plasma::Vector<4, float>(left - 4.0f, base - (float)m_textSize - 3.0f,
                                                                 left + (maximum[0] - minimum[0]) + 8.0f,
                                                                 base + (float)lineHeight * 0.35f));
                y += lineHeight;
            }
        }
    }
    m_engine->endTextDrawing(m_node);
}

bool SpeechWidget::isDialogFinished()
{
    return m_readTime >= getDialogDuration();
}

int SpeechWidget::getDialogDuration()
{
    if (m_dialogIndex >= 0 && m_dialogIndex < static_cast<int>(m_dialogs.size())) {
        int characters = 0;
        for (std::list<Dialog::Phrase>::iterator it = m_dialogs[m_dialogIndex].phrases.begin();
             it != m_dialogs[m_dialogIndex].phrases.end(); it++)
            characters += (int)(1 + it->text.size());
        return characters * m_characterTime;
    }
    return 0;
}

// Draws the next phrase at the text cursor, as far as the time read so far uncovers it
// (m_characterTime milliseconds per character), and returns false once the uncovered text ends
// before it. Punctuation follows the previous word closely and never wraps; a line is 18 units
// high. The words are spaced 14 pixels (3 before punctuation), wrap 30 pixels before the right
// edge into lines 18 apart, and are drawn 10, 25 pixels in.
bool SpeechWidget::drawPhrase(const std::wstring &text, const plasma::Vector<4, float> &color, bool &noSpace,bool *pageFull)
{
    if (text.size() == 0)
        return true;
    int uncovered = m_readTime / m_characterTime;
    if (m_charactersShown > uncovered)
        return false;
    plasma::ScalableFont *font = m_engine->getFontEngine()->getFont(m_font);
    if (!font)
        return true;
    plasma::Matrix<float> matrix;
    m_engine->getModelViewMatrix(matrix);
    plasma::Vector<2, float> minimum;
    plasma::Vector<2, float> maximum;
    font->measure(text, matrix, (float)m_textSize, 0.0f, 0.0f, 0.0f, 0.0f, minimum, maximum, 0, true, -1, false);
    int wordWidth = (int)(maximum[0] - minimum[0]);
    bool punctuation = spoken_tongue::tight(text);
    const int limit=int(getContentWidth())-(pageFull?24:30);
    if(!speech_frame::placeWord(m_textCursor[0],m_textCursor[1],wordWidth,limit,punctuation,noSpace,pageFull!=nullptr)) {
        *pageFull=true;return false;
    }
    noSpace=text==L"-";
    plasma::Vector<2, float> pivot = m_node->transformation()->m_pivot.value();
    // A translated word is led by a mark (plasma/Language.h), which is no letter: it is not counted, and
    // it stays on the part shown so that half a word is not looked up as English.
    const bool marked = !text.empty() && text[0] == plasma::lang::Mark;
    int length = (int)text.size() - (marked ? 1 : 0);
    std::wstring visible = text;
    if (m_charactersShown + length > uncovered) {
        length = uncovered - m_charactersShown;
        visible = text.substr(0, length + (marked ? 1 : 0));
    }
    font->renderText(visible, (float)(m_textCursor[0] + 10) + pivot[0], (float)(m_textCursor[1] + 25) + pivot[1],
                     (float)m_textSize, (float)m_strokeRadius, 0.0f, 0.0f, 0.0f, color.m_elements,
                     plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 1.0f).m_elements,
                     plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements, 0, true);
    font->renderText(visible, (float)(m_textCursor[0] + 10) + pivot[0], (float)(m_textCursor[1] + 25) + pivot[1],
                     (float)m_textSize, 0.0f, 0.0f, 0.0f, 0.0f, color.m_elements,
                     plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements,
                     plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements, 0, true);
    m_textCursor[0] += wordWidth;
    m_charactersShown += length + 1;
    return true;
}
}
