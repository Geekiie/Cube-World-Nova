// VoxelWidget is the customization bench: spirit-cube editing of a weapon, and at a market town's
// bench Alpha's adaption (2.2.15, CustomizationBench.h).
#pragma once
#include "plasma/Widget.h"
#include "cube/CustomizationBench.h"
#include "cube/BenchPiece.h"
#include "cube/ForgeReview.h"
#include "cube/BenchTray.h"
#include "cube/Inventory.h"
#include "cube/Sprite.h"
#include <string>
#include <vector>
namespace cube {
class GameController;
class VoxelWidget : public plasma::Widget {
public:
    VoxelWidget(plasma::Engine *engine, plasma::Node *node, GameController *game);
    virtual void draw();

    // 2.2.15: the bench was used (its object's unused38: CustomizationBench.h Tag and flags, or 0 for
    // an Alpha bench). Clears the piece, the selection and the undo list.
    void open(int benchTag);
    // A piece offered from the bag (tab, index) or worn (equipped, tab -1). A piece the bench cannot
    // work is refused with its reason written in the panel; returns whether it was taken.
    bool offer(int tab, int index, Item *equipped);
    // The left button went down (true: the panel used the click) and came up.
    bool press();
    void release();
    // The pointer moved by (dx, dy) pixels with the middle button, or the left button after a press
    // on the empty view: the piece turns.
    void turn(float dx, float dy);
    bool turning() const { return m_turning; }
    // The wheel over the view: zoom. Keys: Backspace undoes, the arrows turn, Home resets the view.
    bool wheel(int delta);
    bool key(unsigned char key);

    void cancelUpgrade();
    void selectUpgrade();
    // A click on the item's model (Alpha's entry point, kept for callers): see press().
    void placeUpgrade(int material, int level);
    // The upgrade item under the pointer, if any.
    Item *GetHoveredUpgradeItem() { return m_hoveredUpgradeIndex >= 0 ? &m_previewUpgradeItem : 0; }

    Item *m_item; // the piece on the bench (resolved from its slot every frame)
    plasma::Vector<3, float> m_rotation;
    std::vector<ItemStack> m_availableCustomizations; // the palette: material cubes, then spirits
    int m_selectedUpgradeIndex;
    Item m_selectedUpgradeItem; // what a click would place, or the set spirit under the pointer
    GameController *m_game;
    plasma::Vector<3, int> m_voxelPlacementPosition;
    bool m_pointerOnVoxel;
    int m_hoveredUpgradeIndex;
    Item m_previewUpgradeItem;
    bool m_holdingPlacedUpgrade;
    plasma::Vector<3, int> m_upgradePickupLocation;
    int m_upgradePickupMaterial;
    int m_upgradePickupLevel; // Spirit::level
    Sprite m_voxelSprite;     // one white voxel at construction

private:
    enum Tab { TabCubes, TabAdapt };
    enum StepKind { StepPlace, StepMove, StepKnock };
    // One undoable change (this bench visit, this piece only).
    struct Step {
        int kind = StepPlace;
        int group = 0;               // the steps of one change undo together
        plasma::Vector<3, int> at;   // where the cube now is (place, move) or was (knock)
        plasma::Vector<3, int> from; // a moved cube's old place
        int material = 0, level = 0;
        Item refund;                 // the cube a placement used up
    };
    struct Rect { float x = 0, y = 0, w = 0, h = 0; bool in(const plasma::Vector<2, float> &p) const { return p[0] >= x && p[0] < x + w && p[1] >= y && p[1] < y + h; } };

    bool pressInfuse(const plasma::Vector<2,float> &);
    void drawTemper(float, const plasma::Vector<2,float> &, const plasma::Vector<2,float> &);
    void pressTemper(const plasma::Vector<2,float> &);
    void chooseTemper(int);
    void applyTemper();
    void undoTemper();
    void resetInlay();
    int m_recipe=0, m_budget=0, m_paint[6]{};
    bool m_laying=false, m_paidUp=false;
    Item m_draft;
    forge_review::Quote m_order;
    Rect m_swatch[6]{}, m_back{}, m_forward{}, m_apply{}, m_rewind{}, m_abort{};
    Item *resolve();
    void clearPiece();
    void notice(const std::wstring &text, bool warn);
    bool spiritAt(const plasma::Vector<3, int> &p, int *index = 0) const;
    bool solidAt(Sprite *sprite, const plasma::Vector<3, int> &p) const;
    ItemStack *ownedStack(const Item &kind);
    bool setCube(const plasma::Vector<3, int> &at, int group);
    void undo();
    // Patch 759: the held set cube back into the bag (StepKnock records it; Undo puts it back on).
    bool takeOff();
    void adapt();
    void drawCubes(float k, const plasma::Vector<2, float> &origin, const plasma::Vector<2, float> &pointer);
    void drawAdapt(float k, const plasma::Vector<2, float> &origin, const plasma::Vector<2, float> &pointer);
    void drawModel(Sprite *sprite, const Rect &view, const plasma::Vector<2, float> &origin);

    int m_benchTag;
    int m_tab;
    bench::Piece m_piece;
    float m_zoom;
    int m_trayPage=0;
    Rect m_tray{},m_pageTurn[2]{};
    bool turnTray(int direction);
    bool m_grid;
    bool m_turning;
    bool m_pressedView;
    int m_nextGroup;
    std::vector<Step> m_steps;
    std::vector<bool> m_fits;     // per palette entry: a spirit of a power this piece takes
    std::wstring m_notice;
    bool m_noticeWarn;
    unsigned long long m_noticeUntil;
    plasma::Vector<3, int> m_face; // the hit face's outward normal
    // The layout of the last frame, in the widget's own pixels.
    Rect m_view, m_tabs[2], m_buttons[4], m_adaptButton;
    std::vector<Rect> m_cells;
};
}
