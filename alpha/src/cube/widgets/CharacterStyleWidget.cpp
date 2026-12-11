// CharacterStyleWidget edits the player appearance and class.
#include "cube/DefaultBlocks.h"
#include "cube/widgets/CharacterStyleWidget.h"
#include "cube/SpriteIds.h"
#include "plasma/Node.h"
#include "cube/GameController.h"
#include "cube/RaceIds.h"
#include "cube/SoundIds.h"
#include "cube/StarterKit.h"
#include "cube/MageSchools.h"
#include "cube/NovaFolk.h"
#include "cube/OriginStyles.h"
#include "plasma/Engine.h"
#include "plasma/Transformation.h"
#include "plasma/Display.h"
#include "plasma/SmoothMeshShape.h"
#include "plasma/FontEngine.h"
#include "plasma/Font.h"
#include "plasma/ScalableFont.h"
#include <algorithm>
#include <cmath>
#include <sstream>
#include <vector>
namespace cube {

// The hair colour starts golden (255, 200, 50). The palette's input area is 300 x 150 pixels (patch 720, was 280: the bars reach x 321) at
// 10, 200 (2.2.17: 230; 2.2.18: 30, 230, PaletteShift centring it in the wider panel).
namespace {
// 2.2.18: the creation panel grew from 300 to 340 pixels (the Weapon row's labels); the hair
// palette (16 swatches, 285 pixels) moves half of that to stay centred.
constexpr float PaletteShift = 20.0f;
// Patch 712: how many faces and haircuts the chosen race has (updateCreature), for the rows' labels.
int styleCounts[2] = {0, 0};

// Patch 719 (the player: "Change the hair color selector grid to a color wheel, or like color sliders so you can
// have more control over your hair/feature color"): three bars, hue, saturation and brightness, each drawn
// as a run of strips in the colours it would give, with a knob at the chosen place. A press on a bar
// takes its value and holding the button drags it.
constexpr float BarX = 135.0f, BarWidth = 186.0f, BarHeight = 20.0f, BarStrip = 3.0f;
// (the player: "there's just a lot of empty space at the bottom": the bars are spread down to the panel's foot.)
constexpr float BarY[3] = {238.0f, 279.0f, 320.0f};
constexpr float DarkestHair = 0.06f;
constexpr float PanelHeight = 358.0f;
plasma::Vector<4, float> hsv(float h, float s, float v)
{
    h = h - std::floor(h);
    const float f = h * 6.0f;
    const int i = (int)f % 6;
    const float r = f - (float)(int)f, p = v * (1.0f - s), q = v * (1.0f - s * r), u = v * (1.0f - s * (1.0f - r));
    switch (i) {
    case 0: return plasma::Vector<4, float>(v, u, p, 1.0f);
    case 1: return plasma::Vector<4, float>(q, v, p, 1.0f);
    case 2: return plasma::Vector<4, float>(p, v, u, 1.0f);
    case 3: return plasma::Vector<4, float>(p, q, v, 1.0f);
    case 4: return plasma::Vector<4, float>(u, p, v, 1.0f);
    default: return plasma::Vector<4, float>(v, p, q, 1.0f);
    }
}
void toHsv(const plasma::Vector<3, unsigned char> &c, float out[3])
{
    const float r = c[0] / 255.0f, g = c[1] / 255.0f, b = c[2] / 255.0f;
    const float hi = (std::max)(r, (std::max)(g, b)), lo = (std::min)(r, (std::min)(g, b)), d = hi - lo;
    float h = 0.0f;
    if (d > 0.0001f) {
        if (hi == r) h = (g - b) / d;
        else if (hi == g) h = 2.0f + (b - r) / d;
        else h = 4.0f + (r - g) / d;
        h /= 6.0f;
        if (h < 0.0f) h += 1.0f;
    }
    out[0] = h;
    out[1] = hi > 0.0f ? d / hi : 0.0f;
    out[2] = hi;
}
// The bar's colour at t (0..1) with the other two values as chosen.
plasma::Vector<4, float> barColor(int bar, float t, const float chosen[3])
{
    if (bar == 0) return hsv(t * 0.999f, 1.0f, 1.0f);
    if (bar == 1) return hsv(chosen[0], t, (std::max)(chosen[2], 0.35f));
    return hsv(chosen[0], chosen[1], DarkestHair + t * (1.0f - DarkestHair));
}
float barValue(int bar, const float chosen[3])
{
    if (bar == 0) return chosen[0];
    if (bar == 1) return chosen[1];
    return (chosen[2] - DarkestHair) / (1.0f - DarkestHair);
}
}
CharacterStyleWidget::CharacterStyleWidget(plasma::Engine *engine, plasma::Node *node, GameController *game,
                                           plasma::Node *leftButton, plasma::Node *rightButton)
    : Widget(engine, node),
      m_game(game),
      m_race(CharacterRaceChoiceHuman),
      m_class(CharacterClassChoiceWarrior),
      m_gender(0),
      m_face(0),
      m_haircut(0),
      m_hairColor(255, 200, 50),
      m_previewHairColor(255, 255, 255)
{
    toHsv(m_hairColor, m_hairHsv);
    // Patch 721 (the player: "Shrink the height of the box a bit to remove the empty space on the bottom"): the
    // panel GameController made 340 x 388 for the old grid ends a margin under the last bar; the game keeps
    // it at the window's bottom left by its own height.
    if (m_game->m_characterStylePanel)
        m_game->m_characterStylePanel->widget()->resizeTo(340.0f, PanelHeight, true);
    m_raceLeft = leftButton->instance(node);
    m_raceLeft->setTransformation(leftButton->m_transformation->clone());
    m_raceLeft->setDisplay(leftButton->m_display->clone());
    m_raceLeft->connectWidget(L"leftbutton", plasma::WIDGET_EVENT_POINTER_PRESSED, this,
                              &CharacterStyleWidget::decreaseRace, true);
    m_raceRight = rightButton->instance(node);
    m_raceRight->setTransformation(rightButton->m_transformation->clone());
    m_raceRight->setDisplay(rightButton->m_display->clone());
    m_raceRight->connectWidget(L"rightbutton", plasma::WIDGET_EVENT_POINTER_PRESSED, this,
                               &CharacterStyleWidget::increaseRace, true);
    m_classLeft = leftButton->instance(node);
    m_classLeft->setTransformation(leftButton->m_transformation->clone());
    m_classLeft->setDisplay(leftButton->m_display->clone());
    m_classLeft->connectWidget(L"leftbutton", plasma::WIDGET_EVENT_POINTER_PRESSED, this,
                               &CharacterStyleWidget::decreaseClass, true);
    m_classRight = rightButton->instance(node);
    m_classRight->setTransformation(rightButton->m_transformation->clone());
    m_classRight->setDisplay(rightButton->m_display->clone());
    m_classRight->connectWidget(L"rightbutton", plasma::WIDGET_EVENT_POINTER_PRESSED, this,
                                &CharacterStyleWidget::increaseClass, true);
    m_weaponLeft = leftButton->instance(node);
    m_weaponLeft->setTransformation(leftButton->m_transformation->clone());
    m_weaponLeft->setDisplay(leftButton->m_display->clone());
    m_weaponLeft->connectWidget(L"leftbutton", plasma::WIDGET_EVENT_POINTER_PRESSED, this,
                                &CharacterStyleWidget::decreaseWeapon, true);
    m_weaponRight = rightButton->instance(node);
    m_weaponRight->setTransformation(rightButton->m_transformation->clone());
    m_weaponRight->setDisplay(rightButton->m_display->clone());
    m_weaponRight->connectWidget(L"rightbutton", plasma::WIDGET_EVENT_POINTER_PRESSED, this,
                                 &CharacterStyleWidget::increaseWeapon, true);
    m_schoolLeft = leftButton->instance(node);
    m_schoolLeft->setTransformation(leftButton->m_transformation->clone());
    m_schoolLeft->setDisplay(leftButton->m_display->clone());
    m_schoolLeft->connectWidget(L"leftbutton", plasma::WIDGET_EVENT_POINTER_PRESSED, this,
                                &CharacterStyleWidget::decreaseSchool, true);
    m_schoolRight = rightButton->instance(node);
    m_schoolRight->setTransformation(rightButton->m_transformation->clone());
    m_schoolRight->setDisplay(rightButton->m_display->clone());
    m_schoolRight->connectWidget(L"rightbutton", plasma::WIDGET_EVENT_POINTER_PRESSED, this,
                                 &CharacterStyleWidget::increaseSchool, true);
    m_genderLeft = leftButton->instance(node);
    m_genderLeft->setTransformation(leftButton->m_transformation->clone());
    m_genderLeft->setDisplay(leftButton->m_display->clone());
    m_genderLeft->connectWidget(L"leftbutton", plasma::WIDGET_EVENT_POINTER_PRESSED, this,
                                &CharacterStyleWidget::decreaseGender, true);
    m_genderRight = rightButton->instance(node);
    m_genderRight->setTransformation(rightButton->m_transformation->clone());
    m_genderRight->setDisplay(rightButton->m_display->clone());
    m_genderRight->connectWidget(L"rightbutton", plasma::WIDGET_EVENT_POINTER_PRESSED, this,
                                 &CharacterStyleWidget::decreaseGender, true);
    m_faceLeft = leftButton->instance(node);
    m_faceLeft->setTransformation(leftButton->m_transformation->clone());
    m_faceLeft->setDisplay(leftButton->m_display->clone());
    m_faceLeft->connectWidget(L"leftbutton", plasma::WIDGET_EVENT_POINTER_PRESSED, this,
                              &CharacterStyleWidget::decreaseFace, true);
    m_faceRight = rightButton->instance(node);
    m_faceRight->setTransformation(rightButton->m_transformation->clone());
    m_faceRight->setDisplay(rightButton->m_display->clone());
    m_faceRight->connectWidget(L"rightbutton", plasma::WIDGET_EVENT_POINTER_PRESSED, this,
                               &CharacterStyleWidget::increaseFace, true);
    m_haircutLeft = leftButton->instance(node);
    m_haircutLeft->setTransformation(leftButton->m_transformation->clone());
    m_haircutLeft->setDisplay(leftButton->m_display->clone());
    m_haircutLeft->connectWidget(L"leftbutton", plasma::WIDGET_EVENT_POINTER_PRESSED, this,
                                 &CharacterStyleWidget::decreaseHaircut, true);
    m_haircutRight = rightButton->instance(node);
    m_haircutRight->setTransformation(rightButton->m_transformation->clone());
    m_haircutRight->setDisplay(rightButton->m_display->clone());
    m_haircutRight->connectWidget(L"rightbutton", plasma::WIDGET_EVENT_POINTER_PRESSED, this,
                                  &CharacterStyleWidget::increaseHaircut, true);

    plasma::SmoothMeshShape *palette = engine->createSmoothMeshShape();
    palette->m_vertexPositions.resize(4);
    palette->m_vertexColors.resize(4);
    palette->m_vertexPositions.value()[0] = plasma::Vector<2, float>(0.0f, 0.0f);
    palette->m_vertexPositions.value()[1] = plasma::Vector<2, float>(300.0f, 0.0f);
    palette->m_vertexPositions.value()[2] = plasma::Vector<2, float>(300.0f, 150.0f);
    palette->m_vertexPositions.value()[3] = plasma::Vector<2, float>(0.0f, 150.0f);
    palette->m_vertexColors.value()[0] = plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f);
    palette->m_vertexColors.value()[1] = plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f);
    palette->m_vertexColors.value()[2] = plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f);
    palette->m_vertexColors.value()[3] = plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f);
    std::vector<std::vector<int>> faces;
    faces.resize(1);
    faces.back().push_back(0);
    faces.back().push_back(1);
    faces.back().push_back(2);
    faces.back().push_back(3);
    palette->setFaces(faces, true);
    palette->setSubdivisions(0, true);
    palette->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
    plasma::Node *paletteNode = engine->createNode(0, palette, 0, node);
    plasma::Widget *paletteWidget = engine->createWidget(paletteNode);
    paletteWidget->connect(plasma::WIDGET_EVENT_POINTER_PRESSED, this, &CharacterStyleWidget::selectHairColor, true,
                           true);
    // 2.2.17: 30 lower, under the Weapon row. 2.2.18: 20 right, centred in the 340 wide panel.
    getTranslation(paletteNode->m_transformation) = plasma::Vector<2, float>(10.0f + PaletteShift, 230.0f);
    paletteNode->m_transformation->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
}

// The character creation panel: each row's label at the left and the choice centred between its
// two arrow buttons (cyan under the pointer), then the hair colour: the title at 212 above the
// colour bars, three of them (patch 719; hue, saturation, brightness) that replace Alpha's grid
// of 16 colours in 7 shades. Its layout, in pixels: the labels at x 15 and the values centred in the
// width less 110 right of x 100, the rows' baselines 30 apart from 27 (2.2.17: Race, Gender, Class,
// Weapon, Face, Haircut); text 12 high, stroke 3. The panel is 340 x 358 (GameController's 388 cut by this widget; patch 721).
void CharacterStyleWidget::draw()
{
    std::wstringstream text;
    switch (m_race) {
    default:
        if (folk::isChoice(m_race))
            text << folk::title(m_race - CharacterRaceChoiceVulpin);
        break;
    case CharacterRaceChoiceSylph:
        text << L"Sylph";
        break;
    case CharacterRaceChoiceHuman:
        text << L"Human";
        break;
    case CharacterRaceChoiceElf:
        text << L"Elf";
        break;
    case CharacterRaceChoiceDwarf:
        text << L"Dwarf";
        break;
    case CharacterRaceChoiceOrc:
        text << L"Orc";
        break;
    case CharacterRaceChoiceGoblin:
        text << L"Goblin";
        break;
    case CharacterRaceChoiceLizard:
        text << L"Lizard";
        break;
    case CharacterRaceChoiceUndead:
        text << L"Undead";
        break;
    case CharacterRaceChoiceFrogman:
        text << L"Frogman";
        break;
    }
    // Patch 712: each row says how many choices it has, so the added races, faces and haircuts are found.
    text << L"  " << folk::choiceNumber(m_race) << L"/" << folk::choiceCount();
    m_engine->getFontEngine()->renderText(L"resource1.dat", L"Race", 0.0f, 0.0f, 15.0f, 27.0f, 12.0f, 3.0f,
                                          plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f).m_elements,
                                          plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 1.0f).m_elements,
                                          plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements,
                                          plasma::TEXT_FLAGS_NONE, -1.0f, true);
    m_engine->getFontEngine()->renderText(L"resource1.dat", L"Race", 0.0f, 0.0f, 15.0f, 27.0f, 12.0f, 0.0f,
                                          plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f).m_elements,
                                          plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements,
                                          plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements,
                                          plasma::TEXT_FLAGS_NONE, -1.0f, true);
    m_engine->getFontEngine()->renderText(
        L"resource1.dat", text.str(), 0.0f, 0.0f, (getContentWidth() - 110.0f) * 0.5f + 100.0f, 27.0f, 12.0f, 3.0f,
        plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f).m_elements,
        plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 1.0f).m_elements,
        plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements, (1 << plasma::TEXT_CENTER), -1.0f, true);
    m_engine->getFontEngine()->renderText(
        L"resource1.dat", text.str(), 0.0f, 0.0f, (getContentWidth() - 110.0f) * 0.5f + 100.0f, 27.0f, 12.0f, 0.0f,
        plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f).m_elements,
        plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements,
        plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements, (1 << plasma::TEXT_CENTER), -1.0f, true);
    text.str(L"");
    if (m_gender)
        text << "Female";
    else
        text << "Male";
    m_engine->getFontEngine()->renderText(L"resource1.dat", L"Gender", 0.0f, 0.0f, 15.0f, 57.0f, 12.0f, 3.0f,
                                          plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f).m_elements,
                                          plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 1.0f).m_elements,
                                          plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements,
                                          plasma::TEXT_FLAGS_NONE, -1.0f, true);
    m_engine->getFontEngine()->renderText(L"resource1.dat", L"Gender", 0.0f, 0.0f, 15.0f, 57.0f, 12.0f, 0.0f,
                                          plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f).m_elements,
                                          plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements,
                                          plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements,
                                          plasma::TEXT_FLAGS_NONE, -1.0f, true);
    m_engine->getFontEngine()->renderText(
        L"resource1.dat", text.str(), 0.0f, 0.0f, (getContentWidth() - 110.0f) * 0.5f + 100.0f, 57.0f, 12.0f, 3.0f,
        plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f).m_elements,
        plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 1.0f).m_elements,
        plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements, (1 << plasma::TEXT_CENTER), -1.0f, true);
    m_engine->getFontEngine()->renderText(
        L"resource1.dat", text.str(), 0.0f, 0.0f, (getContentWidth() - 110.0f) * 0.5f + 100.0f, 57.0f, 12.0f, 0.0f,
        plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f).m_elements,
        plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements,
        plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements, (1 << plasma::TEXT_CENTER), -1.0f, true);
    text.str(L"");
    switch (m_class) {
    case CharacterClassChoiceRunekeeper:
        text << L"Runekeeper";
        break;
    case CharacterClassChoiceWarrior:
        text << L"Warrior";
        break;
    case CharacterClassChoiceRanger:
        text << L"Ranger";
        break;
    case CharacterClassChoiceMage:
        // 2.2.19: the Class row steps through the mage's four schools (MageSchools.h).
        text << L"Mage";
        break;
    case CharacterClassChoiceRogue:
        text << L"Rogue";
        break;
    }
    m_engine->getFontEngine()->renderText(L"resource1.dat", L"Class", 0.0f, 0.0f, 15.0f, 87.0f, 12.0f, 3.0f,
                                          plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f).m_elements,
                                          plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 1.0f).m_elements,
                                          plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements,
                                          plasma::TEXT_FLAGS_NONE, -1.0f, true);
    m_engine->getFontEngine()->renderText(L"resource1.dat", L"Class", 0.0f, 0.0f, 15.0f, 87.0f, 12.0f, 0.0f,
                                          plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f).m_elements,
                                          plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements,
                                          plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements,
                                          plasma::TEXT_FLAGS_NONE, -1.0f, true);
    m_engine->getFontEngine()->renderText(
        L"resource1.dat", text.str(), 0.0f, 0.0f, (getContentWidth() - 110.0f) * 0.5f + 100.0f, 87.0f, 12.0f, 3.0f,
        plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f).m_elements,
        plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 1.0f).m_elements,
        plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements, (1 << plasma::TEXT_CENTER), -1.0f, true);
    m_engine->getFontEngine()->renderText(
        L"resource1.dat", text.str(), 0.0f, 0.0f, (getContentWidth() - 110.0f) * 0.5f + 100.0f, 87.0f, 12.0f, 0.0f,
        plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f).m_elements,
        plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements,
        plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements, (1 << plasma::TEXT_CENTER), -1.0f, true);
    // 2.2.17: the starting weapon of the chosen class.
    // 2.2.18 (the player: "a lot of the text is too long for the small textbox its in"): the panel is 40
    // wider (340), so the box between the arrows is about 185 pixels and every label of StarterKit.h
    // fits at 12 pixels (the widest, "Sword and shield", is 168 with its stroke); a label that would
    // still not fit (a future one) is drawn smaller, down to 9 pixels, centred between the arrows.
    {
        const std::wstring weapon = starter::loadout(m_class + 1).label;
        const float black[4] = {0.0f, 0.0f, 0.0f, 1.0f}, clear[4] = {0.0f, 0.0f, 0.0f, 0.0f};
        const float ink[4] = {1.0f, 1.0f, 1.0f, 1.0f};
        const float valueX = (getContentWidth() - 110.0f) * 0.5f + 100.0f;
        float size = 12.0f;
        auto *fonts = m_engine->getFontEngine();
        if (plasma::ScalableFont *font = fonts->getFont(L"resource1.dat")) {
            // The room either side of the centre (the rows' shared one) up to the nearer arrow.
            const float left = m_weaponLeft->m_widget->viewX() + m_weaponLeft->m_widget->viewWidth();
            const float right = m_weaponRight->m_widget->viewX();
            const float box = 2.0f * (std::min)(valueX - left, right - valueX) - 8.0f;
            if (box > 20.0f) {
                plasma::Matrix<float> flat;
                flat.identity();
                plasma::Vector<2, float> low{}, high{};
                font->measure(weapon, flat, size, 3.0f, 0.0f, 0.0f, -1.0f, low, high, 0, true, -1, false);
                const float width = high[0] - low[0];
                if (width > box) size = (std::max)(9.0f, size * box / width);
            }
        }
        fonts->renderText(L"resource1.dat", L"Weapon", 0.0f, 0.0f, 15.0f, 117.0f, 12.0f, 3.0f, ink, black, clear,
                          plasma::TEXT_FLAGS_NONE, -1.0f, true);
        fonts->renderText(L"resource1.dat", L"Weapon", 0.0f, 0.0f, 15.0f, 117.0f, 12.0f, 0.0f, ink, clear, clear,
                          plasma::TEXT_FLAGS_NONE, -1.0f, true);
        fonts->renderText(L"resource1.dat", weapon, 0.0f, 0.0f, valueX, 117.0f, size, 3.0f, ink, black, clear,
                          (1 << plasma::TEXT_CENTER), -1.0f, true);
        fonts->renderText(L"resource1.dat", weapon, 0.0f, 0.0f, valueX, 117.0f, size, 0.0f, ink, clear, clear,
                          (1 << plasma::TEXT_CENTER), -1.0f, true);
        if (m_class == CharacterClassChoiceMage) {
        fonts->renderText(L"resource1.dat", L"School", 0.0f, 0.0f, 15.0f, 365.0f, 12.0f, 3.0f, ink, black, clear,
                          plasma::TEXT_FLAGS_NONE, -1.0f, true);
        fonts->renderText(L"resource1.dat", L"School", 0.0f, 0.0f, 15.0f, 365.0f, 12.0f, 0.0f, ink, clear, clear,
                          plasma::TEXT_FLAGS_NONE, -1.0f, true);
        fonts->renderText(L"resource1.dat", mage::schoolName(mage::specAt(ClassMage,m_school)), 0.0f, 0.0f, valueX, 365.0f, size, 3.0f, ink, black, clear,
                          (1 << plasma::TEXT_CENTER), -1.0f, true);
        fonts->renderText(L"resource1.dat", mage::schoolName(mage::specAt(ClassMage,m_school)), 0.0f, 0.0f, valueX, 365.0f, size, 0.0f, ink, clear, clear,
                          (1 << plasma::TEXT_CENTER), -1.0f, true);
        }
    }
    text.str(L"");
    text << L"Face " << m_face + 1;
    if (styleCounts[0] > 0)
        text << L"/" << styleCounts[0];
    m_engine->getFontEngine()->renderText(L"resource1.dat", L"Face", 0.0f, 0.0f, 15.0f, 147.0f, 12.0f, 3.0f,
                                          plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f).m_elements,
                                          plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 1.0f).m_elements,
                                          plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements,
                                          plasma::TEXT_FLAGS_NONE, -1.0f, true);
    m_engine->getFontEngine()->renderText(L"resource1.dat", L"Face", 0.0f, 0.0f, 15.0f, 147.0f, 12.0f, 0.0f,
                                          plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f).m_elements,
                                          plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements,
                                          plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements,
                                          plasma::TEXT_FLAGS_NONE, -1.0f, true);
    m_engine->getFontEngine()->renderText(
        L"resource1.dat", text.str(), 0.0f, 0.0f, (getContentWidth() - 110.0f) * 0.5f + 100.0f, 147.0f, 12.0f, 3.0f,
        plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f).m_elements,
        plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 1.0f).m_elements,
        plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements, (1 << plasma::TEXT_CENTER), -1.0f, true);
    m_engine->getFontEngine()->renderText(
        L"resource1.dat", text.str(), 0.0f, 0.0f, (getContentWidth() - 110.0f) * 0.5f + 100.0f, 147.0f, 12.0f, 0.0f,
        plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f).m_elements,
        plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements,
        plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements, (1 << plasma::TEXT_CENTER), -1.0f, true);
    text.str(L"");
    text << L"Haircut " << m_haircut + 1;
    if (styleCounts[1] > 0)
        text << L"/" << styleCounts[1];
    m_engine->getFontEngine()->renderText(L"resource1.dat", L"Haircut", 0.0f, 0.0f, 15.0f, 177.0f, 12.0f, 3.0f,
                                          plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f).m_elements,
                                          plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 1.0f).m_elements,
                                          plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements,
                                          plasma::TEXT_FLAGS_NONE, -1.0f, true);
    m_engine->getFontEngine()->renderText(L"resource1.dat", L"Haircut", 0.0f, 0.0f, 15.0f, 177.0f, 12.0f, 0.0f,
                                          plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f).m_elements,
                                          plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements,
                                          plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements,
                                          plasma::TEXT_FLAGS_NONE, -1.0f, true);
    m_engine->getFontEngine()->renderText(
        L"resource1.dat", text.str(), 0.0f, 0.0f, (getContentWidth() - 110.0f) * 0.5f + 100.0f, 177.0f, 12.0f, 3.0f,
        plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f).m_elements,
        plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 1.0f).m_elements,
        plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements, (1 << plasma::TEXT_CENTER), -1.0f, true);
    m_engine->getFontEngine()->renderText(
        L"resource1.dat", text.str(), 0.0f, 0.0f, (getContentWidth() - 110.0f) * 0.5f + 100.0f, 177.0f, 12.0f, 0.0f,
        plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f).m_elements,
        plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements,
        plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements, (1 << plasma::TEXT_CENTER), -1.0f, true);
    m_raceLeft->display()->setFillColor(m_raceLeft->widget()->isPointerOver()
                                            ? plasma::Vector<4, float>(0.0f, 1.0f, 1.0f, 1.0f)
                                            : plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f));
    m_raceRight->display()->setFillColor(m_raceRight->widget()->isPointerOver()
                                             ? plasma::Vector<4, float>(0.0f, 1.0f, 1.0f, 1.0f)
                                             : plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f));
    m_genderLeft->display()->setFillColor(m_genderLeft->widget()->isPointerOver()
                                              ? plasma::Vector<4, float>(0.0f, 1.0f, 1.0f, 1.0f)
                                              : plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f));
    m_genderRight->display()->setFillColor(m_genderRight->widget()->isPointerOver()
                                               ? plasma::Vector<4, float>(0.0f, 1.0f, 1.0f, 1.0f)
                                               : plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f));
    m_classLeft->display()->setFillColor(m_classLeft->widget()->isPointerOver()
                                             ? plasma::Vector<4, float>(0.0f, 1.0f, 1.0f, 1.0f)
                                             : plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f));
    m_classRight->display()->setFillColor(m_classRight->widget()->isPointerOver()
                                              ? plasma::Vector<4, float>(0.0f, 1.0f, 1.0f, 1.0f)
                                              : plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f));
    m_weaponLeft->display()->setFillColor(m_weaponLeft->widget()->isPointerOver()
                                              ? plasma::Vector<4, float>(0.0f, 1.0f, 1.0f, 1.0f)
                                              : plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f));
    m_weaponRight->display()->setFillColor(m_weaponRight->widget()->isPointerOver()
                                               ? plasma::Vector<4, float>(0.0f, 1.0f, 1.0f, 1.0f)
                                               : plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f));
    m_faceLeft->display()->setFillColor(m_faceLeft->widget()->isPointerOver()
                                            ? plasma::Vector<4, float>(0.0f, 1.0f, 1.0f, 1.0f)
                                            : plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f));
    m_faceRight->display()->setFillColor(m_faceRight->widget()->isPointerOver()
                                             ? plasma::Vector<4, float>(0.0f, 1.0f, 1.0f, 1.0f)
                                             : plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f));
    m_haircutLeft->display()->setFillColor(m_haircutLeft->widget()->isPointerOver()
                                               ? plasma::Vector<4, float>(0.0f, 1.0f, 1.0f, 1.0f)
                                               : plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f));
    m_haircutRight->display()->setFillColor(m_haircutRight->widget()->isPointerOver()
                                                ? plasma::Vector<4, float>(0.0f, 1.0f, 1.0f, 1.0f)
                                                : plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f));

    text.str(L"");
    text << L"Hair color";
    m_engine->getFontEngine()->renderText(L"resource1.dat", text.str(), 0.0f, 0.0f, getContentWidth() * 0.5f, 212.0f,
                                          12.0f, 3.0f, plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f).m_elements,
                                          plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 1.0f).m_elements,
                                          plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements,
                                          (1 << plasma::TEXT_CENTER), -1.0f, true);
    m_engine->getFontEngine()->renderText(L"resource1.dat", text.str(), 0.0f, 0.0f, getContentWidth() * 0.5f, 212.0f,
                                          12.0f, 0.0f, plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f).m_elements,
                                          plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements,
                                          plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements,
                                          (1 << plasma::TEXT_CENTER), -1.0f, true);

    plasma::Vector<3, unsigned char> previousPreview;
    previousPreview = m_previewHairColor;
    const float pointerX = getPointerOffset()[0];
    if (m_hairDrag >= 0) {
        if (m_game->m_inputs[InputMouseLeft])
            setHairBar(m_hairDrag, (pointerX - BarX) / BarWidth);
        else
            m_hairDrag = -1;
    }
    const plasma::Vector<4, float> chosen = hsv(m_hairHsv[0], m_hairHsv[1], m_hairHsv[2]);
    m_hairColor = plasma::Vector<3, unsigned char>((unsigned char)(chosen[0] * 255.0f + 0.5f),
                                                   (unsigned char)(chosen[1] * 255.0f + 0.5f),
                                                   (unsigned char)(chosen[2] * 255.0f + 0.5f));
    m_previewHairColor = m_hairColor;
    const plasma::Vector<4, float> black(0.0f, 0.0f, 0.0f, 1.0f), white(1.0f, 1.0f, 1.0f, 1.0f), none(0.0f, 0.0f, 0.0f, 0.0f);
    // (the player had the swatch of the chosen colour beside the title removed: the character shows it.)
    static const wchar_t *const barNames[3] = {L"Hue", L"Saturation", L"Brightness"};
    for (int bar = 0; bar < 3; ++bar) {
        const float y = BarY[bar];
        m_engine->getFontEngine()->renderText(L"resource1.dat", barNames[bar], 0.0f, 0.0f, 15.0f, y + 15.0f, 12.0f, 3.0f,
                                              white.m_elements, black.m_elements, none.m_elements,
                                              plasma::TEXT_FLAGS_NONE, -1.0f, true);
        m_engine->getFontEngine()->renderText(L"resource1.dat", barNames[bar], 0.0f, 0.0f, 15.0f, y + 15.0f, 12.0f, 0.0f,
                                              white.m_elements, none.m_elements, none.m_elements,
                                              plasma::TEXT_FLAGS_NONE, -1.0f, true);
        m_engine->fillRectangle(plasma::Vector<2, float>(BarX - 1.0f, y - 1.0f),
                                plasma::Vector<2, float>(BarWidth + 2.0f, BarHeight + 2.0f), black);
        const int strips = (int)(BarWidth / BarStrip);
        for (int i = 0; i < strips; ++i)
            m_engine->fillRectangle(plasma::Vector<2, float>(BarX + i * BarStrip, y),
                                    plasma::Vector<2, float>(BarStrip, BarHeight),
                                    barColor(bar, (i + 0.5f) / strips, m_hairHsv));
        const float knob = BarX + (std::max)(0.0f, (std::min)(1.0f, barValue(bar, m_hairHsv))) * BarWidth;
        m_engine->fillRectangle(plasma::Vector<2, float>(knob - 3.0f, y - 4.0f),
                                plasma::Vector<2, float>(6.0f, BarHeight + 8.0f), black);
        m_engine->fillRectangle(plasma::Vector<2, float>(knob - 2.0f, y - 3.0f),
                                plasma::Vector<2, float>(4.0f, BarHeight + 6.0f), white);
    }
    if (m_previewHairColor != previousPreview)
        updateCreature(true);
}
}

namespace cube {

void CharacterStyleWidget::decreaseClass()
{
    m_game->playSound(SoundMenuSelect, m_game->m_cameraPosition, 1.0f, 1.0f);
    if (--m_class < CharacterClassChoiceWarrior) m_class = CharacterClassChoiceRogue;
    starter::choice() = 0;
    updateCreature(false);
}

void CharacterStyleWidget::increaseClass()
{
    m_game->playSound(SoundMenuSelect, m_game->m_cameraPosition, 1.0f, 1.0f);
    if (++m_class > CharacterClassChoiceRogue) m_class = CharacterClassChoiceWarrior;
    starter::choice() = 0;
    updateCreature(false);
}

void CharacterStyleWidget::decreaseSchool()
{
    m_game->playSound(SoundMenuSelect, m_game->m_cameraPosition, 1.0f, 1.0f);
    m_school = (m_school + mage::SchoolCount - 1) % mage::SchoolCount;
    updateCreature(false);
}

void CharacterStyleWidget::increaseSchool()
{
    m_game->playSound(SoundMenuSelect, m_game->m_cameraPosition, 1.0f, 1.0f);
    m_school = (m_school + 1) % mage::SchoolCount;
    updateCreature(false);
}

// 2.2.17: the previous or next starting weapon of the class (wraps; StarterKit.h loadout()).
void CharacterStyleWidget::decreaseWeapon()
{
    m_game->playSound(SoundMenuSelect, m_game->m_cameraPosition, 1.0f, 1.0f);
    --starter::choice();
    updateCreature(false);
}

void CharacterStyleWidget::increaseWeapon()
{
    m_game->playSound(SoundMenuSelect, m_game->m_cameraPosition, 1.0f, 1.0f);
    ++starter::choice();
    updateCreature(false);
}

// A press on the hair colour's bars: the bar under the pointer takes the value there and follows the
// pointer while the button is held (draw).
void CharacterStyleWidget::selectHairColor()
{
    const float x = getPointerOffset()[0], y = getPointerOffset()[1];
    for (int bar = 0; bar < 3; ++bar)
        if (y >= BarY[bar] - 6.0f && y < BarY[bar] + BarHeight + 6.0f && x >= BarX - 8.0f && x < BarX + BarWidth + 8.0f) {
            m_game->playSound(SoundMenuSelect, m_game->m_cameraPosition, 1.0f, 1.0f);
            m_hairDrag = bar;
            setHairBar(bar, (x - BarX) / BarWidth);
        }
}

void CharacterStyleWidget::setHairBar(int bar, float t)
{
    t = (std::max)(0.0f, (std::min)(1.0f, t));
    if (bar == 0) m_hairHsv[0] = t * 0.999f;
    else if (bar == 1) m_hairHsv[1] = t;
    else m_hairHsv[2] = DarkestHair + t * (1.0f - DarkestHair);
}

void CharacterStyleWidget::decreaseFace()
{
    m_game->playSound(SoundMenuSelect, m_game->m_cameraPosition, 1.0f, 1.0f);
    --m_face;
    updateCreature(false);
}

void CharacterStyleWidget::increaseFace()
{
    m_game->playSound(SoundMenuSelect, m_game->m_cameraPosition, 1.0f, 1.0f);
    ++m_face;
    updateCreature(false);
}

void CharacterStyleWidget::decreaseGender()
{
    m_game->playSound(SoundMenuSelect, m_game->m_cameraPosition, 1.0f, 1.0f);
    m_gender = (m_gender + 1) % 2;
    updateCreature(false);
}

void CharacterStyleWidget::decreaseHaircut()
{
    m_game->playSound(SoundMenuSelect, m_game->m_cameraPosition, 1.0f, 1.0f);
    --m_haircut;
    updateCreature(false);
}

void CharacterStyleWidget::increaseHaircut()
{
    m_game->playSound(SoundMenuSelect, m_game->m_cameraPosition, 1.0f, 1.0f);
    ++m_haircut;
    updateCreature(false);
}

void CharacterStyleWidget::decreaseRace()
{
    m_game->playSound(SoundMenuSelect, m_game->m_cameraPosition, 1.0f, 1.0f);
    // Patch 718 (the player: "Remove the sylph race ... Remove the feline race"): the row steps over them.
    do {
        if (--m_race < CharacterRaceChoiceHuman)
            m_race = CharacterRaceChoiceLast;
    } while (!folk::offered(m_race));
    updateCreature(false);
}

void CharacterStyleWidget::increaseRace()
{
    m_game->playSound(SoundMenuSelect, m_game->m_cameraPosition, 1.0f, 1.0f);
    do {
        if (++m_race > CharacterRaceChoiceLast)
            m_race = CharacterRaceChoiceHuman;
    } while (!folk::offered(m_race));
    updateCreature(false);
}

}

namespace cube {
// The arrows, in pixels: the left ones at x 100, the right ones 15 from the right edge, the rows
// 30 apart from y 12 (as draw's labels).
void CharacterStyleWidget::resized()
{
    m_raceLeft->m_widget->moveTo(100.0f, 12.0f, true);
    {
        plasma::Widget *widget = m_raceRight->m_widget;
        widget->moveTo(viewWidth() - widget->viewWidth() - 15.0f, 12.0f, true);
    }
    m_genderLeft->m_widget->moveTo(100.0f, 42.0f, true);
    {
        plasma::Widget *widget = m_genderRight->m_widget;
        widget->moveTo(viewWidth() - widget->viewWidth() - 15.0f, 42.0f, true);
    }
    m_classLeft->m_widget->moveTo(100.0f, 72.0f, true);
    {
        plasma::Widget *widget = m_classRight->m_widget;
        widget->moveTo(viewWidth() - widget->viewWidth() - 15.0f, 72.0f, true);
    }
    m_weaponLeft->m_widget->moveTo(100.0f, 102.0f, true);
    {
        plasma::Widget *widget = m_weaponRight->m_widget;
        widget->moveTo(viewWidth() - widget->viewWidth() - 15.0f, 102.0f, true);
    }
    m_schoolLeft->m_widget->moveTo(100.0f, 350.0f, true);
    {
        plasma::Widget *widget = m_schoolRight->m_widget;
        widget->moveTo(viewWidth() - widget->viewWidth() - 15.0f, 350.0f, true);
    }
    m_faceLeft->m_widget->moveTo(100.0f, 132.0f, true);
    {
        plasma::Widget *widget = m_faceRight->m_widget;
        widget->moveTo(viewWidth() - widget->viewWidth() - 15.0f, 132.0f, true);
    }
    m_haircutLeft->m_widget->moveTo(100.0f, 162.0f, true);
    {
        plasma::Widget *widget = m_haircutRight->m_widget;
        widget->moveTo(viewWidth() - widget->viewWidth() - 15.0f, 162.0f, true);
    }
}

// The choices of a new character: the first race, class and gender, the first face and haircut,
// and the default hair colours.
void CharacterStyleWidget::reset()
{
    m_gender = 0;
    m_race = CharacterRaceChoiceHuman;
    m_class = CharacterClassChoiceWarrior;
    m_school = 0;
    starter::choice() = 0;
    m_haircut = 0;
    m_face = 0;
    m_hairColor = plasma::Vector<3, unsigned char>(255, 200, 50);
    m_previewHairColor = plasma::Vector<3, unsigned char>(255, 255, 255);
    toHsv(m_hairColor, m_hairHsv);
    m_hairDrag = -1;
}

// Applies the chosen race, gender, class, face, haircut and hair colour to the player creature and
// rebuilds its appearance and starting equipment. Faces and haircuts wrap within the model ranges
// of the creature race. The parameter is not read.
void CharacterStyleWidget::updateCreature(bool)
{
    m_game->m_world.enterRegions();
    // The creature race of the chosen race and gender (male, female).
    switch (m_race) {
    default:
        if (folk::isChoice(m_race))
            m_game->m_player->m_entityData.race = folk::raceOfChoice(m_race, m_gender);
        break;
    case CharacterRaceChoiceSylph:
        m_game->m_player->m_entityData.race = m_gender + RaceSylphMale;
        break;
    case CharacterRaceChoiceHuman:
        m_game->m_player->m_entityData.race = m_gender + RaceHumanMale;
        break;
    case CharacterRaceChoiceElf:
        m_game->m_player->m_entityData.race = m_gender + RaceElfMale;
        break;
    case CharacterRaceChoiceDwarf:
        m_game->m_player->m_entityData.race = m_gender + RaceDwarfMale;
        break;
    case CharacterRaceChoiceOrc:
        m_game->m_player->m_entityData.race = m_gender + RaceOrcMale;
        break;
    case CharacterRaceChoiceGoblin:
        m_game->m_player->m_entityData.race = m_gender + RaceGoblinMale;
        break;
    case CharacterRaceChoiceLizard:
        m_game->m_player->m_entityData.race = m_gender + RaceLizardmanMale;
        break;
    case CharacterRaceChoiceUndead:
        m_game->m_player->m_entityData.race = m_gender + RaceUndeadMale;
        break;
    case CharacterRaceChoiceFrogman:
        m_game->m_player->m_entityData.race = m_gender + RaceFrogmanMale;
        break;
    }
    m_schoolLeft->setVisible(m_class == CharacterClassChoiceMage);
    m_schoolRight->setVisible(m_class == CharacterClassChoiceMage);
    m_game->m_player->m_entityData.classType = m_class + 1;
    // 2.2.19: a new mage starts in the school chosen on the Class row; every other class in its first.
    m_game->m_player->m_entityData.specialization =
        (unsigned char)(m_class == CharacterClassChoiceMage ? mage::specAt(ClassMage, m_school) : 0);

    // The model ranges of the creature race: faces firstFace..lastFace, haircuts
    // firstHaircut..lastHaircut.
    int firstFace = SpriteHumanHeadM01;
    int lastFace = SpriteHumanHeadM06;
    int firstHaircut = SpriteHumanHairM01;
    int lastHaircut = SpriteHumanHairM15;
    switch (m_game->m_player->m_entityData.race) {
    // Patch 716: the Sylph and the five folk count the faces of the pack's table, and the features the
    // shown face's frame offers (NovaFolk.h).
    case RaceSylphMale:
    case RaceSylphFemale:
    case RaceVulpinMale: case RaceVulpinFemale: case RaceBarkinMale: case RaceBarkinFemale:
    case RaceTidekinMale: case RaceTidekinFemale: case RaceEmberkinMale: case RaceEmberkinFemale:
    case RacePlumekinMale: case RacePlumekinFemale: {
        const int race = m_game->m_player->m_entityData.race;
        const int count = (std::max)(1, folk::faces(race));
        const int shown = m_face < 0 ? count - 1 : m_face >= count ? 0 : m_face;
        firstFace = firstHaircut = 0;
        lastFace = count - 1;
        lastHaircut = (std::max)(1, folk::features(race, shown)) - 1;
        break;
    }
    case RaceElfMale:
        firstFace = SpriteElfHeadM01;
        lastFace = SpriteElfHeadM04;
        firstHaircut = SpriteElfHairM01;
        lastHaircut = SpriteElfHairM10;
        break;
    case RaceElfFemale:
        firstFace = SpriteElfHeadF01;
        lastFace = SpriteElfHeadF06;
        firstHaircut = SpriteElfHairF01;
        lastHaircut = SpriteElfHairF10;
        break;
    case RaceHumanFemale:
        firstFace = SpriteHumanHeadF01;
        lastFace = SpriteHumanHeadF06;
        firstHaircut = SpriteHumanHairF01;
        lastHaircut = SpriteHumanHairF07;
        break;
    case RaceDwarfMale:
        firstFace = SpriteDwarfHeadM01;
        lastFace = SpriteDwarfHeadM05;
        firstHaircut = SpriteDwarfHairM01;
        lastHaircut = SpriteDwarfHairM03;
        break;
    case RaceDwarfFemale:
        firstFace = SpriteDwarfHeadF01;
        lastFace = SpriteDwarfHeadF05;
        firstHaircut = SpriteDwarfHairF01;
        lastHaircut = SpriteDwarfHairF05;
        break;
    case RaceGoblinMale:
        firstFace = SpriteGoblinHeadM01;
        lastFace = SpriteGoblinHeadM05;
        firstHaircut = SpriteGoblinHairM01;
        lastHaircut = SpriteGoblinHairM06;
        break;
    case RaceGoblinFemale:
        firstFace = SpriteGoblinHeadF01;
        lastFace = SpriteGoblinHeadF05;
        firstHaircut = SpriteGoblinHairF01;
        lastHaircut = SpriteGoblinHairF06;
        break;
    case RaceOrcMale:
        firstFace = SpriteOrcHeadM01;
        lastFace = SpriteOrcHeadM05;
        firstHaircut = SpriteOrcHairM01;
        lastHaircut = SpriteOrcHairM10;
        break;
    case RaceOrcFemale:
        firstFace = SpriteOrcHeadF01;
        lastFace = SpriteOrcHeadF05;
        firstHaircut = SpriteOrcHairF01;
        lastHaircut = SpriteOrcHairF04;
        break;
    case RaceLizardmanMale:
        firstFace = SpriteLizardHeadM01;
        lastFace = SpriteLizardHeadM02;
        firstHaircut = SpriteLizardHairM01;
        lastHaircut = SpriteLizardHairM06;
        break;
    case RaceLizardmanFemale:
        firstFace = SpriteLizardHeadF01;
        lastFace = SpriteLizardHeadF05;
        firstHaircut = SpriteLizardHairM01;
        lastHaircut = SpriteLizardHairM06;
        break;
    case RaceUndeadMale:
        firstFace = SpriteUndeadHeadM01;
        lastFace = SpriteUndeadHeadM06;
        firstHaircut = SpriteUndeadHairM01;
        lastHaircut = SpriteUndeadHairM06;
        break;
    case RaceUndeadFemale:
        firstFace = SpriteUndeadHeadF01;
        lastFace = SpriteUndeadHeadF06;
        firstHaircut = SpriteUndeadHairF01;
        lastHaircut = SpriteUndeadHairF06;
        break;
    case RaceFrogmanMale:
        firstFace = SpriteFrogmanHeadM01;
        lastFace = SpriteFrogmanHeadM05;
        firstHaircut = SpriteFrogmanHairM01;
        lastHaircut = SpriteFrogmanHairM05;
        break;
    case RaceFrogmanFemale:
        firstFace = SpriteFrogmanHeadF01;
        lastFace = SpriteFrogmanHeadF04;
        firstHaircut = SpriteFrogmanHairF01;
        lastHaircut = SpriteFrogmanHairF04;
        break;
    }
    int faces = lastFace - firstFace + 1;
    // Patch 712: Alpha's own races have three more faces and ten more haircuts after Wollay's (OriginStyles.h).
    if (const int more = origin_styles::faces(m_game->m_player->m_entityData.race))
        faces = more;
    if (m_face < 0)
        m_face = faces - 1;
    if (m_face >= faces)
        m_face = 0;
    styleCounts[0] = faces;
    styleCounts[1] = 0;
    if (firstHaircut >= 0) {
        int haircuts = lastHaircut - firstHaircut + 1;
        if (const int more = origin_styles::haircuts(m_game->m_player->m_entityData.race))
            haircuts = more;
        styleCounts[1] = haircuts;
        if (m_haircut < 0)
            m_haircut = haircuts - 1;
        if (m_haircut >= haircuts)
            m_haircut = 0;
    }

    m_game->m_player->m_playerData->face = origin_styles::styleFace(m_game->m_player->m_entityData.race, m_face);
    m_game->m_player->m_playerData->haircut = origin_styles::styleHaircut(m_game->m_player->m_entityData.race, m_haircut);
    m_game->m_player->m_playerData->hairColor = m_previewHairColor;
    m_game->m_player->m_playerData->race = m_race;
    m_game->m_player->m_playerData->gender = m_gender;
    Creature::Appearance &appearance = m_game->m_player->m_entityData.appearance;
    appearance = Creature::Appearance();
    fillAppearance(m_game->m_player->m_entityData.race, m_game->m_player->m_entityData.appearance,
                   m_game->m_player->m_playerData);
    m_game->equipNewCharacter();
    m_game->m_world.leaveRegions();
}
}
