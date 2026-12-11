// CharacterStyleWidget displays character appearance and class controls.
#pragma once
#include "plasma/Widget.h"
#include "cube/CreatureIds.h"
namespace cube {
class GameController;

enum CharacterClassChoice {
    CharacterClassChoiceWarrior,
    CharacterClassChoiceRanger,
    CharacterClassChoiceMage,
    CharacterClassChoiceRogue,
    CharacterClassChoiceRunekeeper
};
class CharacterStyleWidget : public plasma::Widget {
public:
    CharacterStyleWidget(plasma::Engine *, plasma::Node *, GameController *, plasma::Node *leftButton,
                         plasma::Node *rightButton);
    virtual void draw();
    virtual void resized();
    void decreaseRace();
    void increaseRace();
    void decreaseClass();
    void increaseClass();
    void increaseSchool();
    void decreaseSchool();
    // 2.2.17: the starting weapon (StarterKit.h loadouts of the chosen class).
    void decreaseWeapon();
    void increaseWeapon();
    void decreaseGender();
    void decreaseFace();
    void increaseFace();
    void decreaseHaircut();
    void increaseHaircut();
    void selectHairColor();
    void setHairBar(int bar, float t);
    void reset();
    void updateCreature(bool);
    GameController *m_game;
    plasma::Node *m_raceLeft;
    plasma::Node *m_raceRight;
    plasma::Node *m_classLeft;
    plasma::Node *m_classRight;
    plasma::Node *m_schoolLeft;
    plasma::Node *m_schoolRight;
    plasma::Node *m_weaponLeft;
    plasma::Node *m_weaponRight;
    plasma::Node *m_genderLeft;
    plasma::Node *m_genderRight;
    plasma::Node *m_faceLeft;
    plasma::Node *m_faceRight;
    plasma::Node *m_haircutLeft;
    plasma::Node *m_haircutRight;
    int m_race;   // wraps 0..7
    int m_class;  // wraps 0..3
    int m_school = 0; // 2.2.19: a mage's school (MageSchools.h: 0 fire, 1 water, 2 earth, 3 electric)
    int m_gender; // (gender + 1) % 2
    int m_face;
    int m_haircut;
    plasma::Vector<3, unsigned char> m_hairColor;
    plasma::Vector<3, unsigned char> m_previewHairColor;
    // Patch 719: the hair colour as its three bars hold it (hue, saturation, brightness, each 0..1) and the
    // bar being dragged (-1: none).
    float m_hairHsv[3] = {0.0f, 0.0f, 1.0f};
    int m_hairDrag = -1;
};
}
