// OptionsWidget displays display and gameplay settings.
#pragma once
#include "plasma/Widget.h"
#include "cube/Options.h"
#include <vector>
namespace cube {
class GameController;
class OptionsWidget : public plasma::Widget {
public:
    OptionsWidget(plasma::Engine *engine, plasma::Node *node, GameController *game, plasma::Node *leftButton,
                  plasma::Node *rightButton, plasma::Node *actionButtonTemplate);
    virtual void draw();
    virtual void resized();
    // Each option has paired decrease and increase handlers; fullscreen cycles in either direction.
    void AntiAliasingDecrease();
    void AntiAliasingIncrease();
    void CameraSmoothnessDecrease();
    void CameraSmoothnessIncrease();
    void CameraSpeedDecrease();
    void CameraSpeedIncrease();
    // Increasing the minimum time step lowers the FPS limit.
    void FPSLimitDecrease();
    void FPSLimitIncrease();
    void FullscreenIncrease();
    void InvertYToggle();
    void BloomToggle(); // 2.2.9: Options::bloom on and off
    // 2.2.16: the graphics preset (Low, Medium, High, Custom) and the shadows and particle effects;
    // changing bloom, shadows or particles makes the preset Custom.
    void GraphicsDecrease();
    void GraphicsIncrease();
    void ShadowsDecrease();
    void ShadowsIncrease();
    void ParticlesDecrease();
    void ParticlesIncrease();
    void LanguageDecrease();
    void LanguageIncrease();
    // Patch 757: General > Interface, Nova's look or Alpha's (InterfaceStyle.h); taken on Apply or OK.
    void InterfaceToggle();
    int m_interfaceStyle = 0;
    plasma::Node *m_previousInterface = nullptr;
    plasma::Node *m_nextInterface = nullptr;
    void MusicVolumeDecrease();
    void MusicVolumeIncrease();
    void RenderDistanceDecrease();
    void RenderDistanceIncrease();
    void ResolutionDecrease();
    void ResolutionIncrease();
    void SoundVolumeDecrease();
    void SoundVolumeIncrease();
    void setOptions(const Options &options);
    // Apply applies options, Cancel hides the parent, and OK does both.
    void Apply();
    void Cancel();
    void Ok();
    void Controls();
    // 2.2.17: the action row is drawn by draw(); m_hoveredAction is the button under the pointer
    // (0 Apply, 1 Controls, 2 OK, 3 Cancel, -1 none) and clickAction runs it (true if one was hit).
    bool clickAction();
    int m_hoveredAction = -1;
    // The Language row opens a list of the languages (plasma/Language.h), each in its own writing;
    // clickAction opens it, picks from it and closes it.
    bool m_languageOpen = false;
    bool m_overLanguageField = false;
    int m_hoveredLanguage = -1;
    void FullscreenDecrease();
    std::vector<plasma::Vector<2, int>> m_resolutions; // width/height pairs
    GameController *m_game;
    plasma::Node *m_previousFullscreen;
    plasma::Node *m_nextFullscreen;
    plasma::Node *m_previousResolution;
    plasma::Node *m_nextResolution;
    plasma::Node *m_previousAntiAliasing;
    plasma::Node *m_nextAntiAliasing;
    plasma::Node *m_previousRenderDistance;
    plasma::Node *m_nextRenderDistance;
    plasma::Node *m_previousSoundVolume;
    plasma::Node *m_nextSoundVolume;
    plasma::Node *m_previousMusicVolume;
    plasma::Node *m_nextMusicVolume;
    plasma::Node *m_previousCameraSpeed;
    plasma::Node *m_nextCameraSpeed;
    plasma::Node *m_previousCameraSmoothness;
    plasma::Node *m_nextCameraSmoothness;
    plasma::Node *m_previousInvertY;
    plasma::Node *m_nextInvertY;
    plasma::Node *m_previousMinTimeStep;
    plasma::Node *m_nextMinTimeStep;
    plasma::Node *m_previousBloom;
    plasma::Node *m_nextBloom;
    plasma::Node *m_previousGraphics;
    plasma::Node *m_nextGraphics;
    plasma::Node *m_previousShadows;
    plasma::Node *m_nextShadows;
    plasma::Node *m_previousParticles;
    plasma::Node *m_nextParticles;
    plasma::Node *m_previousLanguage;
    plasma::Node *m_nextLanguage;
    plasma::Node *m_applyButton;
    plasma::Node *m_okButton;
    plasma::Node *m_controlsButton;
    plasma::Node *m_cancelButton;
    Options m_options;
    int m_resolutionIndex;
};
}
