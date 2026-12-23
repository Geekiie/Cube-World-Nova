// OptionsWidget edits and applies display and gameplay settings.
#include "cube/DefaultBlocks.h"
#include "cube/NovaSkin.h"
#include "cube/WollayControls.h"
#include "cube/ControllerPage.h" // patch 717: the Controller button
#include "cube/InterfaceStyle.h" // patch 757: the Interface row
#include "cube/widgets/OptionsWidget.h"
#include "cube/GameController.h"
#include <iostream>
#include <fstream>
#include "plasma/Node.h"
#include "plasma/Display.h"
#include "plasma/Engine.h"
#include "plasma/FontEngine.h"
#include "plasma/Font.h"
#include "plasma/Language.h"
#include <sstream>
#include <cmath>
namespace cube {
// The arrow buttons' steps and the settings' bounds (anonymous: this file's own). The camera's
// speed and smoothness, the render distance and the volumes are percentages; minTimeStep is the
// frame's minimum in milliseconds.
namespace {
enum {
    MaximumAntiAliasing = 2
};
enum {
    CameraSmoothnessStep = 5
};
enum {
    MaximumCameraSmoothness = 100
};
enum {
    CameraSpeedStep = 5
};
enum {
    MinimumCameraSpeed = 10
};
enum {
    MaximumCameraSpeed = 100
};
enum {
    MaximumMinTimeStep = 50
};
enum {
    VolumeStep = 10
}; // the music's and the sounds'
enum {
    MaximumVolume = 100
};
enum {
    RenderDistanceStep = 5
};
enum {
    MinimumRenderDistance = 25
};
enum {
    MaximumRenderDistance = 100
};
}

// Each option gets a copy of the left and right arrow buttons; Apply, OK and Cancel are copies of
// the plain button. The action buttons are 110 x 15 pixels.
OptionsWidget::OptionsWidget(plasma::Engine *engine, plasma::Node *node, GameController *game, plasma::Node *leftButton,
                             plasma::Node *rightButton, plasma::Node *actionButtonTemplate)
    : Widget(engine, node),
      m_game(game)
{
    m_resolutionIndex = 0;
    m_previousFullscreen = leftButton->instance(node);
    m_previousFullscreen->setTransformation(leftButton->m_transformation->clone());
    m_previousFullscreen->setDisplay(leftButton->m_display->clone());
    m_previousFullscreen->connectWidget(L"leftbutton", plasma::WIDGET_EVENT_POINTER_PRESSED, this,
                                        &OptionsWidget::FullscreenDecrease, true);
    m_nextFullscreen = rightButton->instance(node);
    m_nextFullscreen->setTransformation(rightButton->m_transformation->clone());
    m_nextFullscreen->setDisplay(rightButton->m_display->clone());
    m_nextFullscreen->connectWidget(L"rightbutton", plasma::WIDGET_EVENT_POINTER_PRESSED, this,
                                    &OptionsWidget::FullscreenIncrease, true);
    m_previousResolution = leftButton->instance(node);
    m_previousResolution->setTransformation(leftButton->m_transformation->clone());
    m_previousResolution->setDisplay(leftButton->m_display->clone());
    m_previousResolution->connectWidget(L"leftbutton", plasma::WIDGET_EVENT_POINTER_PRESSED, this,
                                        &OptionsWidget::ResolutionDecrease, true);
    m_nextResolution = rightButton->instance(node);
    m_nextResolution->setTransformation(rightButton->m_transformation->clone());
    m_nextResolution->setDisplay(rightButton->m_display->clone());
    m_nextResolution->connectWidget(L"rightbutton", plasma::WIDGET_EVENT_POINTER_PRESSED, this,
                                    &OptionsWidget::ResolutionIncrease, true);
    m_previousAntiAliasing = leftButton->instance(node);
    m_previousAntiAliasing->setTransformation(leftButton->m_transformation->clone());
    m_previousAntiAliasing->setDisplay(leftButton->m_display->clone());
    m_previousAntiAliasing->connectWidget(L"leftbutton", plasma::WIDGET_EVENT_POINTER_PRESSED, this,
                                          &OptionsWidget::AntiAliasingDecrease, true);
    m_nextAntiAliasing = rightButton->instance(node);
    m_nextAntiAliasing->setTransformation(rightButton->m_transformation->clone());
    m_nextAntiAliasing->setDisplay(rightButton->m_display->clone());
    m_nextAntiAliasing->connectWidget(L"rightbutton", plasma::WIDGET_EVENT_POINTER_PRESSED, this,
                                      &OptionsWidget::AntiAliasingIncrease, true);
    m_previousRenderDistance = leftButton->instance(node);
    m_previousRenderDistance->setTransformation(leftButton->m_transformation->clone());
    m_previousRenderDistance->setDisplay(leftButton->m_display->clone());
    m_previousRenderDistance->connectWidget(L"leftbutton", plasma::WIDGET_EVENT_POINTER_PRESSED, this,
                                            &OptionsWidget::RenderDistanceDecrease, true);
    m_nextRenderDistance = rightButton->instance(node);
    m_nextRenderDistance->setTransformation(rightButton->m_transformation->clone());
    m_nextRenderDistance->setDisplay(rightButton->m_display->clone());
    m_nextRenderDistance->connectWidget(L"rightbutton", plasma::WIDGET_EVENT_POINTER_PRESSED, this,
                                        &OptionsWidget::RenderDistanceIncrease, true);
    m_previousSoundVolume = leftButton->instance(node);
    m_previousSoundVolume->setTransformation(leftButton->m_transformation->clone());
    m_previousSoundVolume->setDisplay(leftButton->m_display->clone());
    m_previousSoundVolume->connectWidget(L"leftbutton", plasma::WIDGET_EVENT_POINTER_PRESSED, this,
                                         &OptionsWidget::SoundVolumeDecrease, true);
    m_nextSoundVolume = rightButton->instance(node);
    m_nextSoundVolume->setTransformation(rightButton->m_transformation->clone());
    m_nextSoundVolume->setDisplay(rightButton->m_display->clone());
    m_nextSoundVolume->connectWidget(L"rightbutton", plasma::WIDGET_EVENT_POINTER_PRESSED, this,
                                     &OptionsWidget::SoundVolumeIncrease, true);
    m_previousMusicVolume = leftButton->instance(node);
    m_previousMusicVolume->setTransformation(leftButton->m_transformation->clone());
    m_previousMusicVolume->setDisplay(leftButton->m_display->clone());
    m_previousMusicVolume->connectWidget(L"leftbutton", plasma::WIDGET_EVENT_POINTER_PRESSED, this,
                                         &OptionsWidget::MusicVolumeDecrease, true);
    m_nextMusicVolume = rightButton->instance(node);
    m_nextMusicVolume->setTransformation(rightButton->m_transformation->clone());
    m_nextMusicVolume->setDisplay(rightButton->m_display->clone());
    m_nextMusicVolume->connectWidget(L"rightbutton", plasma::WIDGET_EVENT_POINTER_PRESSED, this,
                                     &OptionsWidget::MusicVolumeIncrease, true);
    m_previousCameraSpeed = leftButton->instance(node);
    m_previousCameraSpeed->setTransformation(leftButton->m_transformation->clone());
    m_previousCameraSpeed->setDisplay(leftButton->m_display->clone());
    m_previousCameraSpeed->connectWidget(L"leftbutton", plasma::WIDGET_EVENT_POINTER_PRESSED, this,
                                         &OptionsWidget::CameraSpeedDecrease, true);
    m_nextCameraSpeed = rightButton->instance(node);
    m_nextCameraSpeed->setTransformation(rightButton->m_transformation->clone());
    m_nextCameraSpeed->setDisplay(rightButton->m_display->clone());
    m_nextCameraSpeed->connectWidget(L"rightbutton", plasma::WIDGET_EVENT_POINTER_PRESSED, this,
                                     &OptionsWidget::CameraSpeedIncrease, true);
    m_previousCameraSmoothness = leftButton->instance(node);
    m_previousCameraSmoothness->setTransformation(leftButton->m_transformation->clone());
    m_previousCameraSmoothness->setDisplay(leftButton->m_display->clone());
    m_previousCameraSmoothness->connectWidget(L"leftbutton", plasma::WIDGET_EVENT_POINTER_PRESSED, this,
                                              &OptionsWidget::CameraSmoothnessDecrease, true);
    m_nextCameraSmoothness = rightButton->instance(node);
    m_nextCameraSmoothness->setTransformation(rightButton->m_transformation->clone());
    m_nextCameraSmoothness->setDisplay(rightButton->m_display->clone());
    m_nextCameraSmoothness->connectWidget(L"rightbutton", plasma::WIDGET_EVENT_POINTER_PRESSED, this,
                                          &OptionsWidget::CameraSmoothnessIncrease, true);
    m_previousInvertY = leftButton->instance(node);
    m_previousInvertY->setTransformation(leftButton->m_transformation->clone());
    m_previousInvertY->setDisplay(leftButton->m_display->clone());
    m_previousInvertY->connectWidget(L"leftbutton", plasma::WIDGET_EVENT_POINTER_PRESSED, this,
                                     &OptionsWidget::InvertYToggle, true);
    m_nextInvertY = rightButton->instance(node);
    m_nextInvertY->setTransformation(rightButton->m_transformation->clone());
    m_nextInvertY->setDisplay(rightButton->m_display->clone());
    m_nextInvertY->connectWidget(L"rightbutton", plasma::WIDGET_EVENT_POINTER_PRESSED, this,
                                 &OptionsWidget::InvertYToggle, true);
    m_previousMinTimeStep = leftButton->instance(node);
    m_previousMinTimeStep->setTransformation(leftButton->m_transformation->clone());
    m_previousMinTimeStep->setDisplay(leftButton->m_display->clone());
    m_previousMinTimeStep->connectWidget(L"leftbutton", plasma::WIDGET_EVENT_POINTER_PRESSED, this,
                                         &OptionsWidget::FPSLimitDecrease, true);
    m_nextMinTimeStep = rightButton->instance(node);
    m_nextMinTimeStep->setTransformation(rightButton->m_transformation->clone());
    m_nextMinTimeStep->setDisplay(rightButton->m_display->clone());
    m_nextMinTimeStep->connectWidget(L"rightbutton", plasma::WIDGET_EVENT_POINTER_PRESSED, this,
                                     &OptionsWidget::FPSLimitIncrease, true);
    m_previousBloom = leftButton->instance(node);
    m_previousBloom->setTransformation(leftButton->m_transformation->clone());
    m_previousBloom->setDisplay(leftButton->m_display->clone());
    m_previousBloom->connectWidget(L"leftbutton", plasma::WIDGET_EVENT_POINTER_PRESSED, this,
                                   &OptionsWidget::BloomToggle, true);
    m_nextBloom = rightButton->instance(node);
    m_nextBloom->setTransformation(rightButton->m_transformation->clone());
    m_nextBloom->setDisplay(rightButton->m_display->clone());
    m_nextBloom->connectWidget(L"rightbutton", plasma::WIDGET_EVENT_POINTER_PRESSED, this,
                               &OptionsWidget::BloomToggle, true);
    // 2.2.16: the graphics preset, the shadows and the particle effects.
    auto arrowPair = [&](plasma::Node *&previous, plasma::Node *&next, void (OptionsWidget::*down)(),
                         void (OptionsWidget::*up)()) {
        previous = leftButton->instance(node);
        previous->setTransformation(leftButton->m_transformation->clone());
        previous->setDisplay(leftButton->m_display->clone());
        previous->connectWidget(L"leftbutton", plasma::WIDGET_EVENT_POINTER_PRESSED, this, down, true);
        next = rightButton->instance(node);
        next->setTransformation(rightButton->m_transformation->clone());
        next->setDisplay(rightButton->m_display->clone());
        next->connectWidget(L"rightbutton", plasma::WIDGET_EVENT_POINTER_PRESSED, this, up, true);
    };
    arrowPair(m_previousGraphics, m_nextGraphics, &OptionsWidget::GraphicsDecrease, &OptionsWidget::GraphicsIncrease);
    arrowPair(m_previousShadows, m_nextShadows, &OptionsWidget::ShadowsDecrease, &OptionsWidget::ShadowsIncrease);
    arrowPair(m_previousParticles, m_nextParticles, &OptionsWidget::ParticlesDecrease, &OptionsWidget::ParticlesIncrease);
    arrowPair(m_previousInterface, m_nextInterface, &OptionsWidget::InterfaceToggle, &OptionsWidget::InterfaceToggle); // patch 757
    m_previousLanguage = leftButton->instance(node);
    m_previousLanguage->setTransformation(leftButton->m_transformation->clone());
    m_previousLanguage->setDisplay(leftButton->m_display->clone());
    m_previousLanguage->connectWidget(L"leftbutton", plasma::WIDGET_EVENT_POINTER_PRESSED, this,
                                      &OptionsWidget::LanguageDecrease, true);
    m_nextLanguage = rightButton->instance(node);
    m_nextLanguage->setTransformation(rightButton->m_transformation->clone());
    m_nextLanguage->setDisplay(rightButton->m_display->clone());
    m_nextLanguage->connectWidget(L"rightbutton", plasma::WIDGET_EVENT_POINTER_PRESSED, this,
                                  &OptionsWidget::LanguageIncrease, true);
    m_controlsButton = actionButtonTemplate->clone(node);
    m_controlsButton->widget()->resizeTo(107.0f, 15.0f, true);
    m_controlsButton->setText(L"Controls");
    m_controlsButton->widget()->connect(plasma::WIDGET_EVENT_POINTER_PRESSED, this, &OptionsWidget::Controls, true, true);
    m_applyButton = actionButtonTemplate->clone(node);
    m_okButton = actionButtonTemplate->clone(node);
    m_cancelButton = actionButtonTemplate->clone(node);
    m_applyButton->widget()->resizeTo(88.0f, 15.0f, true);
    m_applyButton->setText(L"Apply");
    m_okButton->widget()->resizeTo(65.0f, 15.0f, true);
    m_okButton->setText(L"OK");
    m_cancelButton->widget()->resizeTo(94.0f, 15.0f, true);
    m_cancelButton->setText(L"Cancel");
    m_applyButton->widget()->connect(plasma::WIDGET_EVENT_POINTER_PRESSED, this, &OptionsWidget::Apply, true, true);
    m_okButton->widget()->connect(plasma::WIDGET_EVENT_POINTER_PRESSED, this, &OptionsWidget::Ok, true, true);
    m_cancelButton->widget()->connect(plasma::WIDGET_EVENT_POINTER_PRESSED, this, &OptionsWidget::Cancel, true, true);
    // 2.2.17 (the player: "The apply controls ok and cancel buttons obstruct the settings menu"): the
    // template buttons' drawn size did not follow their view size at the menus' scale, so they rose
    // over the last rows as the card grew. The widget now draws its own action row under the rows
    // (draw) and GameController::handleButtonDown clicks it (clickAction); these stay hidden.
    m_hoveredAction = -1;
    for (plasma::Node *action : {m_controlsButton, m_applyButton, m_okButton, m_cancelButton})
        action->setVisible(false);
}

// The options card (2.2.6), 460 pixels wide: under the header ("Options", the skin's) four
// sections, DISPLAY (mode, resolution, anti-aliasing, render distance, FPS limit, and from 2.2.9
// bloom, which made the card 26 pixels taller: NovaMenuLayout.h; from 2.2.16 the graphics preset,
// shadows and particle effects, 78 taller again), AUDIO (sound
// and music volume), CAMERA (speed, smoothness, inverted Y) and GENERAL (language). Each row is
// 26 pixels: its name at x 20 (10 px), and its value centred in a rounded field between the row's
// arrow buttons (from x 230 to 15 from the right edge); the row under the pointer is lit. The
// action buttons (Apply, Controls, OK, Cancel) share the footer: 2.2.17, a row of their own 18
// pixels under the last row (Language ends at 520), 28 high, so the card is 590 tall
// (NovaMenuLayout.h).
// Patch 757: GENERAL gained Interface (Nova or Vanilla) above Language, which stays the last row (its
// list opens upward from it); the card is 26 pixels taller (616, NovaMenuLayout.h).
namespace {
enum { OptionRows = 16 };
const int OptionSection[OptionRows] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 2, 2, 2, 3, 3};
const wchar_t *const OptionSectionNames[4] = {L"DISPLAY", L"AUDIO", L"CAMERA", L"GENERAL"};
const wchar_t *const OptionNames[OptionRows] = {L"Mode", L"Resolution", L"Anti-aliasing", L"Render distance",
                                        L"FPS limit", L"Graphics", L"Bloom", L"Shadows", L"Particle effects", L"Sound effects", L"Music", L"Camera speed", L"Camera smoothness",
                                        L"Invert Y axis", L"Interface", L"Language"};
// The top of row `row`: 26 pixels a row from y 42, each section starting 22 lower.
float optionRowTop(int row)
{
    float y = 42.0f;
    for (int i = 0; i <= row && i < OptionRows; ++i) {
        if (i == 0 || OptionSection[i] != OptionSection[i - 1])
            y += 22.0f;
        if (i < row)
            y += 26.0f;
    }
    return y;
}
// 2.2.17: the action row, at 1x: its top (18 under the last row's foot), height and side inset.
float actionRowTop() { return optionRowTop(OptionRows - 1) + 26.0f + 18.0f; }
// Patch 717 (the player: "Did the controller support get added? ... Neither in options."): a fifth button, Controller,
// opens the controls editor on its controller page. The row's order (m_hoveredAction, clickAction) is now
// 0 Apply, 1 Controls, 2 Controller, 3 OK, 4 Cancel.
enum { ActionRowHeight = 28, ActionInset = 20, ActionGap = 10, ActionCount = 5, ActionOk = 3 };
const wchar_t *const ActionNames[ActionCount] = {L"Apply", L"Controls", L"Controller", L"OK", L"Cancel"};
}

void OptionsWidget::draw()
{
    skin::useEngine(m_engine);
    std::wstring values[OptionRows];
    {
        std::wstringstream text;
        text << (m_options.fullscreen ? L"Fullscreen" : L"Windowed");
        values[0] = text.str();
        text.str(L"");
        if (!m_resolutions.empty())
            text << m_resolutions[m_resolutionIndex][0] << L" x " << m_resolutions[m_resolutionIndex][1];
        values[1] = text.str();
        text.str(L"");
        if (m_options.antiAliasing <= 0)
            text << L"Off";
        else
            text << m_options.antiAliasing * 2 << L"x";
        values[2] = text.str();
        text.str(L"");
        text << m_options.renderDistance << L"%";
        values[3] = text.str();
        text.str(L"");
        if (m_options.minTimeStep > 0)
            text << 1000 / m_options.minTimeStep << L" FPS";
        else
            text << L"Unlimited";
        values[4] = text.str();
        {
            static const wchar_t *const presets[4] = {L"Low (original)", L"Medium", L"High", L"Custom"};
            static const wchar_t *const shadows[3] = {L"Original", L"Low", L"High"};
            static const wchar_t *const particles[4] = {L"Original", L"Low", L"Medium", L"High"};
            values[5] = presets[m_options.graphics < 0 ? 0 : m_options.graphics > 3 ? 3 : m_options.graphics];
            values[6] = m_options.bloom ? L"On" : L"Off";
            values[7] = shadows[m_options.shadows < 0 ? 0 : m_options.shadows > 2 ? 2 : m_options.shadows];
            values[8] = particles[m_options.particles < 0 ? 0 : m_options.particles > 3 ? 3 : m_options.particles];
        }
        text.str(L"");
        text << m_options.soundVolume << L"%";
        values[9] = text.str();
        text.str(L"");
        text << m_options.musicVolume << L"%";
        values[10] = text.str();
        text.str(L"");
        text << m_options.cameraSpeed << L"%";
        values[11] = text.str();
        text.str(L"");
        text << m_options.cameraSmoothness << L"%";
        values[12] = text.str();
        text.str(L"");
        text << (m_options.invertY ? L"On" : L"Off");
        values[13] = text.str();
        text.str(L"");
        values[14] = ui_style::name(m_interfaceStyle); // patch 757
        // The language in its own writing (never translated: Mark).
        values[15] = std::wstring(1, plasma::lang::Mark) + plasma::lang::tongue(m_options.language).name;
    }
    // Laid out at the menus' scale (NovaMenuLayout.h sizes the card 460 x 574 times it).
    const float k = skin::state().scale;
    const plasma::Vector<2, float> pointer = getPointerOffset();
    const float width = getContentWidth();
    for (int row = 0; row < OptionRows; ++row) {
        const float top = optionRowTop(row) * k;
        if (!ui_style::vanilla() && (row == 0 || OptionSection[row] != OptionSection[row - 1]))
            skin::section(OptionSectionNames[OptionSection[row]], 16.0f * k, top - 7.0f * k, width - 32.0f * k, false);
        const bool over = !m_languageOpen && pointer[0] >= 10.0f * k && pointer[0] < width - 10.0f * k && pointer[1] >= top && pointer[1] < top + 26.0f * k;
        if (ui_style::vanilla()) {
            if (row == OptionRows-1) m_overLanguageField=over;
            skin::text(OptionNames[row],20.f*k,top+18.f*k,skin::fitSize(OptionNames[row],11.f,200.f*k),skin::rgba(1,1,1),0,false,2.f);
            skin::text(values[row],(width+215.f*k)*.5f,top+18.f*k,skin::fitSize(values[row],11.f,166.f*k),skin::rgba(over?.2f:1.f,1,1),1,false,2.f);
            continue;
        }
        if (over)
            skin::rounded(skin::Rect{10.0f * k, top + k, width - 20.0f * k, 24.0f * k}, skin::kr(3), skin::rgba(.60f, .85f, 1.f, .12f));
        const skin::Rect field{230.0f * k, top + 3.0f * k, width - 245.0f * k, 20.0f * k};
        if (row == OptionRows - 1) m_overLanguageField = over;
        skin::rounded(field, skin::kr(3), over ? skin::rgba(.86f, .97f, 1.f) : skin::rgba(.40f, .46f, .58f));
        skin::rounded(skin::inset(field, float(skin::kr(1.5f))), skin::kr(2), skin::rgba(.04f, .05f, .07f, .95f),
                      skin::rgba(.07f, .08f, .11f, .95f));
        skin::text(OptionNames[row], 20.0f * k, top + 18.0f * k, 10.0f, skin::pal::ink, 0, false, 2.0f);
        skin::text(values[row], field.cx(), top + 18.0f * k, 10.0f, skin::rgba(1.f, 1.f, 1.f), 1, false, 2.0f);
        // The Language row has no arrows: a mark at the field's end says it opens a list.
        if (row == OptionRows - 1)
            skin::arrow(skin::snap(field.r() - 14.0f * k), skin::snap(field.cy()), skin::kr(5), m_languageOpen ? 0 : 1,
                        over || m_languageOpen ? skin::rgba(.55f, .90f, 1.f) : skin::rgba(1.f, 1.f, 1.f));
    }
    // 2.2.17: the action row under the rows, behind a rule; OK is the confirming (teal) button.
    {
        const float top = actionRowTop() * k, height = ActionRowHeight * k;
        const float inset = ActionInset * k, gap = ActionGap * k;
        const float each = (width - 2.0f * inset - (ActionCount - 1) * gap) / ActionCount;
        const bool down = m_engine->isButtonDown(plasma::MOUSE_BUTTON_LEFT);
        m_hoveredAction = -1;
        skin::divider(16.0f * k, top - 9.0f * k, width - 32.0f * k, skin::rgba(.60f, .68f, .82f, .50f));
        // Five buttons are narrower than four were: one letter size for the row, small enough for its longest name.
        float widest = 1.0f;
        for (int i = 0; i < ActionCount; ++i) widest = (std::max)(widest, skin::textWidth(ActionNames[i], 11.0f));
        const float letters = 11.0f * (std::min)(1.0f, (each - 12.0f * k) / widest);
        for (int i = 0; i < ActionCount; ++i) {
            const skin::Rect q{inset + i * (each + gap), top, each, height};
            const bool over = !m_languageOpen && pointer[0] >= q.x && pointer[0] < q.r() && pointer[1] >= q.y && pointer[1] < q.b();
            if (over)
                m_hoveredAction = i;
            skin::button(q, over, over && down, i == ActionOk);
            skin::text(ActionNames[i], q.cx(), q.y + 19.0f * k, letters, skin::rgba(1.f, 1.f, 1.f), 1, false, 2.0f);
        }
    }
    // The open language list: two columns over the rows above the Language row, drawn last so that it
    // covers them. The row arrows are hidden meanwhile (they would show through and take the click).
    m_hoveredLanguage = -1;
    if (m_languageOpen) {
        const int count = plasma::lang::count(), perColumn = (count + 1) / 2;
        const float lineHeight = 22.0f * k, pad = 6.0f * k;
        const skin::Rect list{16.0f * k, optionRowTop(OptionRows - 1) * k - perColumn * lineHeight - 2.0f * pad - 2.0f * k,
                              width - 32.0f * k, perColumn * lineHeight + 2.0f * pad};
        skin::shadow(list, skin::kr(4));
        skin::rounded(list, skin::kr(4), skin::rgba(.86f, .97f, 1.f));
        skin::rounded(skin::inset(list, float(skin::kr(1.5f))), skin::kr(3), skin::rgba(.05f, .06f, .09f, .98f),
                      skin::rgba(.08f, .09f, .13f, .98f));
        const float column = (list.w - 2.0f * pad) / 2.0f;
        for (int i = 0; i < count; ++i) {
            const skin::Rect q{list.x + pad + (i / perColumn) * column, list.y + pad + (i % perColumn) * lineHeight,
                               column, lineHeight};
            const bool over = pointer[0] >= q.x && pointer[0] < q.r() && pointer[1] >= q.y && pointer[1] < q.b();
            if (over) {
                m_hoveredLanguage = i;
                skin::rounded(skin::inset(q, k), skin::kr(3), skin::rgba(.60f, .85f, 1.f, .22f));
            }
            const bool chosen = i == m_options.language;
            if (chosen) skin::fill(q.x + 4.0f * k, q.y + 7.0f * k, 3.0f * k, lineHeight - 14.0f * k, skin::rgba(.38f, .92f, .86f));
            skin::text(std::wstring(1, plasma::lang::Mark) + plasma::lang::tongue(i).name, q.x + 14.0f * k,
                       q.y + 16.0f * k, 10.0f, chosen ? skin::rgba(.55f, 1.f, .92f) : over ? skin::rgba(1.f, 1.f, 1.f) : skin::pal::ink,
                       0, false, 2.0f);
        }
    }
    skin::flush(false);
    plasma::Node *arrows[32] = {m_previousInterface, m_nextInterface, m_previousGraphics, m_nextGraphics, m_previousShadows, m_nextShadows,
                                m_previousParticles, m_nextParticles,m_previousFullscreen, m_nextFullscreen, m_previousResolution, m_nextResolution,
                                m_previousAntiAliasing, m_nextAntiAliasing, m_previousRenderDistance, m_nextRenderDistance,
                                m_previousSoundVolume, m_nextSoundVolume, m_previousMusicVolume, m_nextMusicVolume,
                                m_previousCameraSpeed, m_nextCameraSpeed, m_previousCameraSmoothness, m_nextCameraSmoothness,
                                m_previousInvertY, m_nextInvertY, m_previousMinTimeStep, m_nextMinTimeStep,
                                m_previousBloom, m_nextBloom, m_previousLanguage, m_nextLanguage};
    for (plasma::Node *arrow : arrows) {
        arrow->display()->setFillColor(arrow->widget()->isPointerOver() ? plasma::Vector<4, float>(0.0f, 1.0f, 1.0f, 1.0f)
                                                                         : plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f));
        arrow->setVisible(!m_languageOpen && arrow != m_previousLanguage && arrow != m_nextLanguage);
    }
}

void OptionsWidget::AntiAliasingDecrease()
{
    --m_options.antiAliasing;
    m_options.antiAliasing = m_options.antiAliasing < 0 ? 0 : m_options.antiAliasing;
}

void OptionsWidget::AntiAliasingIncrease()
{
    ++m_options.antiAliasing;
    m_options.antiAliasing =
        m_options.antiAliasing > MaximumAntiAliasing ? MaximumAntiAliasing : m_options.antiAliasing;
}

void OptionsWidget::InterfaceToggle()
{
    m_interfaceStyle = m_interfaceStyle == ui_style::Vanilla ? ui_style::Nova : ui_style::Vanilla;
}

void OptionsWidget::Apply()
{
    ui_style::choose(m_interfaceStyle); // patch 757: before applyOptions saves options.cfg
    m_game->applyOptions(m_options);
    plasma::lang::select(m_options.language);
}

void OptionsWidget::CameraSmoothnessDecrease()
{
    m_options.cameraSmoothness -= CameraSmoothnessStep;
    m_options.cameraSmoothness = m_options.cameraSmoothness < 0 ? 0 : m_options.cameraSmoothness;
}

void OptionsWidget::CameraSmoothnessIncrease()
{
    m_options.cameraSmoothness += CameraSmoothnessStep;
    m_options.cameraSmoothness =
        m_options.cameraSmoothness > MaximumCameraSmoothness ? MaximumCameraSmoothness : m_options.cameraSmoothness;
}

void OptionsWidget::CameraSpeedDecrease()
{
    m_options.cameraSpeed -= CameraSpeedStep;
    m_options.cameraSpeed = m_options.cameraSpeed < MinimumCameraSpeed ? MinimumCameraSpeed : m_options.cameraSpeed;
}

void OptionsWidget::CameraSpeedIncrease()
{
    m_options.cameraSpeed += CameraSpeedStep;
    m_options.cameraSpeed = m_options.cameraSpeed > MaximumCameraSpeed ? MaximumCameraSpeed : m_options.cameraSpeed;
}

// Closes the options screen (its parent widget's node).
void OptionsWidget::Cancel()
{
    m_hoveredAction = -1;
    m_languageOpen = false;
    // 2.2.222: Cancel (and Esc) throws the unapplied edits away; they used to wait on the card and go in
    // with the next OK.
    if (m_game) setOptions(m_game->m_options);
    getParentWidget()->getNode()->setVisible(false);
}

// 2.2.17: a left click on the drawn action row (GameController::handleButtonDown, while the card is
// shown): the button under the pointer at the last frame.
bool OptionsWidget::clickAction()
{
    // The language list: a click on a language takes it, a click anywhere else only closes the list.
    if (m_languageOpen) {
        if (m_hoveredLanguage >= 0) m_options.language = m_hoveredLanguage;
        m_languageOpen = false;
        m_hoveredLanguage = -1;
        return true;
    }
    if (m_overLanguageField) {
        m_languageOpen = true;
        return true;
    }
    const int action = m_hoveredAction;
    m_hoveredAction = -1;
    switch (action) {
    case 0: Apply(); break;
    case 1: Controls(); break;
    case 2: controls::openController(m_game); break; // patch 717
    case 3: Ok(); break;
    case 4: Cancel(); break;
    default: return false;
    }
    return true;
}

void OptionsWidget::FPSLimitDecrease()
{
    ++m_options.minTimeStep;
    m_options.minTimeStep = m_options.minTimeStep > MaximumMinTimeStep ? MaximumMinTimeStep : m_options.minTimeStep;
}

void OptionsWidget::FPSLimitIncrease()
{
    --m_options.minTimeStep;
    m_options.minTimeStep = m_options.minTimeStep < 0 ? 0 : m_options.minTimeStep;
}

void OptionsWidget::FullscreenDecrease()
{
    m_options.fullscreen = (m_options.fullscreen + 1) % 2;
}

void OptionsWidget::FullscreenIncrease()
{
    m_options.fullscreen = (m_options.fullscreen + 1) % 2;
}

void OptionsWidget::BloomToggle()
{
    m_options.bloom = !m_options.bloom;
    m_options.graphics = 3;
}

void OptionsWidget::GraphicsDecrease()
{
    m_options.applyPreset(m_options.graphics >= 3 ? 2 : (m_options.graphics + 2) % 3);
}

void OptionsWidget::GraphicsIncrease()
{
    m_options.applyPreset(m_options.graphics >= 3 ? 0 : (m_options.graphics + 1) % 3);
}

void OptionsWidget::ShadowsDecrease()
{
    m_options.shadows = (m_options.shadows + 2) % 3;
    m_options.graphics = 3;
}

void OptionsWidget::ShadowsIncrease()
{
    m_options.shadows = (m_options.shadows + 1) % 3;
    m_options.graphics = 3;
}

void OptionsWidget::ParticlesDecrease()
{
    m_options.particles = (m_options.particles + 3) % 4;
    m_options.graphics = 3;
}

void OptionsWidget::ParticlesIncrease()
{
    m_options.particles = (m_options.particles + 1) % 4;
    m_options.graphics = 3;
}

void OptionsWidget::InvertYToggle()
{
    m_options.invertY = !m_options.invertY;
}

void OptionsWidget::LanguageDecrease()
{
    m_options.language = (m_options.language + plasma::lang::count() - 1) % plasma::lang::count();
}

void OptionsWidget::LanguageIncrease()
{
    m_options.language = (m_options.language + 1) % plasma::lang::count();
}

void OptionsWidget::MusicVolumeDecrease()
{
    m_options.musicVolume -= VolumeStep;
    m_options.musicVolume = m_options.musicVolume < 0 ? 0 : m_options.musicVolume;
}

void OptionsWidget::MusicVolumeIncrease()
{
    m_options.musicVolume += VolumeStep;
    m_options.musicVolume = m_options.musicVolume > MaximumVolume ? MaximumVolume : m_options.musicVolume;
}

// Applies the options and closes the screen.
void OptionsWidget::Controls()
{
    controls::open(m_game);
}

void OptionsWidget::Ok()
{
    m_hoveredAction = -1;
    m_languageOpen = false;
    ui_style::choose(m_interfaceStyle); // patch 757
    m_game->applyOptions(m_options);
    plasma::lang::select(m_options.language);
    getParentWidget()->getNode()->setVisible(false);
}

void OptionsWidget::RenderDistanceDecrease()
{
    m_options.renderDistance -= RenderDistanceStep;
    m_options.renderDistance =
        m_options.renderDistance < MinimumRenderDistance ? MinimumRenderDistance : m_options.renderDistance;
}

void OptionsWidget::RenderDistanceIncrease()
{
    m_options.renderDistance += RenderDistanceStep;
    m_options.renderDistance =
        m_options.renderDistance > MaximumRenderDistance ? MaximumRenderDistance : m_options.renderDistance;
}

// The arrows stand at the ends of each row's field (OptionsWidget::draw): the left ones at x 230,
// the right ones 15 from the right edge, centred on the row; the action buttons share the footer,
// 20 from the edges.
void OptionsWidget::resized()
{
    plasma::Node *rows[OptionRows][2] = {{m_previousFullscreen, m_nextFullscreen},
                                 {m_previousResolution, m_nextResolution},
                                 {m_previousAntiAliasing, m_nextAntiAliasing},
                                 {m_previousRenderDistance, m_nextRenderDistance},
                                 {m_previousMinTimeStep, m_nextMinTimeStep},
                                 {m_previousGraphics, m_nextGraphics},
                                 {m_previousBloom, m_nextBloom},
                                 {m_previousShadows, m_nextShadows},
                                 {m_previousParticles, m_nextParticles},
                                 {m_previousSoundVolume, m_nextSoundVolume},
                                 {m_previousMusicVolume, m_nextMusicVolume},
                                 {m_previousCameraSpeed, m_nextCameraSpeed},
                                 {m_previousCameraSmoothness, m_nextCameraSmoothness},
                                 {m_previousInvertY, m_nextInvertY},
                                 {m_previousInterface, m_nextInterface},
                                 {m_previousLanguage, m_nextLanguage}};
    const float k = skin::state().scale;
    for (int row = 0; row < OptionRows; ++row) {
        const float middle = (optionRowTop(row) + 13.0f) * k;
        skin::fitLeaf(rows[row][0]);
        skin::fitLeaf(rows[row][1]);
        plasma::Widget *left = rows[row][0]->m_widget;
        plasma::Widget *right = rows[row][1]->m_widget;
        left->moveTo(230.0f * k, middle - left->getViewHeight() * 0.5f, true);
        right->moveTo(viewWidth() - right->viewWidth() - 15.0f * k, middle - right->getViewHeight() * 0.5f, true);
    }
    // 2.2.17: the action buttons are drawn by draw() in their own row; the hidden template
    // buttons are parked at the card's top left, out of the way of the pointer.
    for (plasma::Node *action : {m_applyButton, m_controlsButton, m_okButton, m_cancelButton})
        if (action && action->m_widget)
            action->m_widget->moveTo(0.0f, 0.0f, true);
}

void OptionsWidget::ResolutionDecrease()
{
    --m_resolutionIndex;
    if (m_resolutionIndex < 0)
        m_resolutionIndex = 0;
    if (!m_resolutions.empty()) {
        m_options.resolutionX = m_resolutions[m_resolutionIndex % m_resolutions.size()][0];
        m_options.resolutionY = m_resolutions[m_resolutionIndex % m_resolutions.size()][1];
    }
}

void OptionsWidget::ResolutionIncrease()
{
    ++m_resolutionIndex;
    if (m_resolutionIndex >= static_cast<int>(m_resolutions.size()))
        m_resolutionIndex = (int)(m_resolutions.size() - 1);
    if (!m_resolutions.empty()) {
        m_options.resolutionX = m_resolutions[m_resolutionIndex % m_resolutions.size()][0];
        m_options.resolutionY = m_resolutions[m_resolutionIndex % m_resolutions.size()][1];
    }
}

void OptionsWidget::SoundVolumeDecrease()
{
    m_options.soundVolume -= VolumeStep;
    m_options.soundVolume = m_options.soundVolume < 0 ? 0 : m_options.soundVolume;
}

void OptionsWidget::SoundVolumeIncrease()
{
    m_options.soundVolume += VolumeStep;
    m_options.soundVolume = m_options.soundVolume > MaximumVolume ? MaximumVolume : m_options.soundVolume;
}

void OptionsWidget::setOptions(const Options &options)
{
    m_options = options;
    m_interfaceStyle = ui_style::chosen(); // patch 757
    m_languageOpen = false;
    if (m_options.language < 0 || m_options.language >= plasma::lang::count()) m_options.language = 0;
    m_resolutionIndex = 0;
    for (int i = 0; i < static_cast<int>(m_resolutions.size()); ++i) {
        if (m_resolutions[i] == plasma::Vector<2, int>(options.resolutionX, options.resolutionY))
            m_resolutionIndex = i;
    }
    if (!m_resolutions.empty()) {
        m_options.resolutionX = m_resolutions[m_resolutionIndex % m_resolutions.size()][0];
        m_options.resolutionY = m_resolutions[m_resolutionIndex % m_resolutions.size()][1];
    }
}
}
