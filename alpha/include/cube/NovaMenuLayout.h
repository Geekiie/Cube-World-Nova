#pragma once
// Nova's menu layout (2.2.6). Alpha placed each menu window on its own (the bag above the screen's
// middle, the equipment slots in two columns under it, the stats card at the left, crafting and
// trade beside the bag). Nova arranges them as one spread, like a book open on two pages:
// - the bag (B / I) is always the right page: a 9-column grid under its tab strip, the purse in
//   its footer;
// - the left page is the character sheet (CharacterWidget: the player's figure between the
//   equipment slots, or the Stats page), or, while another screen is open with the bag, that
//   screen: a vendor's list (with its deal line), crafting (category rail, recipe list and the
//   recipe's detail side by side), the skills, the identifier, the adapter or the voxel editor;
// - on wide windows (the whole row fits with 40 pixels to spare) the sheet stays open to the
//   left of that screen as a third page;
// - a screen open without the bag stands alone in the middle; crafting too narrow for its row
//   stacks the detail under the list.
// The spread is centred between the top of the screen and the in-play HUD (the bars and hotbar,
// about 130 pixels at the bottom) and fits from 1024 x 768 up.
//
// arrange() runs once a frame from GameController::update and from GameController::resize; it
// moves and resizes nodes only when the window size or the set of open screens changed.
#include "cube/GameController.h"
#include "cube/widgets/BlueprintPreviewWidget.h"
#include "cube/widgets/CharacterWidget.h"
#include "cube/widgets/InventoryWidget.h"
#include "cube/widgets/OptionsWidget.h"
#include "cube/widgets/SystemWidget.h"
#include "cube/widgets/VoxelWidget.h"
#include "plasma/Node.h"
#include "plasma/Shape.h"
#include "plasma/Transformation.h"
#include "plasma/Widget.h"
#include "cube/NovaSkin.h"
#include <algorithm>
#include <cmath>

namespace cube {
namespace menus {

enum {
    BagWidth = 445,     // nine 45-pixel columns from x 10, the scroll column at the right
    PageHeight = 430,   // the bag, the sheet, the vendor and the crafting pages
    PageGap = 12,
    TabRoom = 34,       // the bag's tab strip above its top edge
    HudRoom = 130,      // the in-play HUD at the bottom of the screen
    TopRoom = 44,       // the top-left life bar
    BagFooter = 30,     // the purse
    VendorFooter = 62,  // the deal line
    RailWidth = 44,     // crafting's category tabs on the list's left edge
    DetailWidth = 310,  // the recipe's detail
    BenchWidth = 430,   // 2.2.15: the customization bench (VoxelWidget)
    BenchHeight = 480
};

struct State {
    int width = -1, height = -1;
    unsigned open = 0;
    bool sheet = false; // the character sheet is shown with the bag this frame
};
inline State &state() { static State s; return s; }
// Whether the character sheet (and so the equipment slots) is shown.
inline bool sheetShown() { return state().sheet; }

// A panel and the widget inside it: moveIntoWidget gives the inner widget the panel's size only
// once, so both are resized (the inner widget's resized() lays out its grid, buttons and rows).
inline void sizeWidget(plasma::Widget *widget, float w, float h)
{
    if (widget && (std::fabs(widget->viewWidth() - w) > .5f || std::fabs(widget->getViewHeight() - h) > .5f))
        widget->resizeTo(w, h, true);
}
inline void sizePanel(plasma::Node *panel, float w, float h, plasma::Widget *inner = nullptr)
{
    if (!panel || !panel->widget()) return;
    sizeWidget(panel->widget(), w, h);
    sizeWidget(inner, w, h);
}
inline void placePanel(plasma::Node *panel, float x, float y)
{
    if (!panel || !panel->widget()) return;
    panel->widget()->setViewPosition(plasma::Vector<2, float>(std::floor(x + .5f), std::floor(y + .5f)), true);
}
inline float widthOf(plasma::Node *panel) { return panel && panel->widget() ? panel->widget()->viewWidth() : 0.f; }
inline float heightOf(plasma::Node *panel) { return panel && panel->widget() ? panel->widget()->getViewHeight() : 0.f; }

// The lists' own insets: the header strip over the grid, the footers, the scroll track between
// the arrows.
inline void listInsets(GameController &g)
{
    if (g.m_inventoryWidget) {
        g.m_inventoryWidget->m_footer = BagFooter;
        g.m_inventoryWidget->m_trackTop = 60;
        g.m_inventoryWidget->m_trackBottom = BagFooter + 34;
    }
    if (g.m_tradeWidget) {
        g.m_tradeWidget->m_footer = VendorFooter;
        g.m_tradeWidget->m_trackTop = 60;
        g.m_tradeWidget->m_trackBottom = VendorFooter + 34;
    }
    if (g.m_craftingWidget) {
        g.m_craftingWidget->m_footer = 0;
        g.m_craftingWidget->m_trackTop = 60;
        g.m_craftingWidget->m_trackBottom = 34;
    }
}

// A leaf node (a cell, a tab icon, an arrow, an equipment slot) drawn at the menus' scale: its
// deformation. Plasma's hit tests follow the node's matrix. Panels are not deformed: plasma's
// view sizes and positions are in screen pixels, so they are sized and laid out at scale instead.
inline void scaleNode(plasma::Node *node, float scale)
{
    if (!node || !node->transformation()) return;
    plasma::Matrix<float> &deformation = node->transformation()->m_deformation.value();
    if (std::fabs(deformation.m_elements[0] - scale) < 1e-4f && std::fabs(deformation.m_elements[5] - scale) < 1e-4f) return;
    deformation.identity();
    deformation.scale(scale, scale, 1.f);
    node->transformation()->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
}

// The menus' scale for a window (2.2.8 readability): about height / 640 (1.125 at 720p, 1.69 at
// 1080p, 2.25 at 1440p), never below 1, and small enough that the bag and the sheet side by side
// (877 x 464 at 1x) fit between the screen's edges, the top-left life bar and the HUD.
// widest: the widest 1x row that should fit side by side (crafting beside the bag), so a 1080p
// screen shows crafting's list and detail side by side instead of stacked.
inline float scaleFor(int W, int H, float widest)
{
    const float byHeight = float(H) / 640.f;
    const float byWidth = float(W - 20) / (std::max)(widest, float(CharacterWidget::SheetWidth + PageGap + BagWidth));
    const float byRoom = float(H - TopRoom - HudRoom) / float(PageHeight + TabRoom);
    return (std::max)(1.f, (std::min)(3.f, (std::min)(byHeight, (std::min)(byWidth, byRoom))));
}

// The equipment slot boxes on the sheet at (x, y), at scale S: each slot's square (its shape)
// where CharacterWidget::slotPlace puts it on the sheet. A box's matrix scales about its pivot.
inline void placeSlots(GameController &g, float x, float y, float S)
{
    for (int i = 0; i < (int)g.m_equipmentBoxes.size(); ++i) {
        plasma::Node *box = g.m_equipmentBoxes[i];
        plasma::Shape *shape = box ? box->getShape() : nullptr;
        if (!box || !shape) continue;
        const plasma::Vector<2, float> lo = shape->getMinimum(), hi = shape->getMaximum();
        // Each slot's caption is written under it, so a slot leaves room for one line of caption
        // before the next slot in its column: at most SlotPitch - 20 tall at 1x.
        const float native = (std::max)(1.f, hi[1] - lo[1]);
        const float fit = (std::min)(1.f, float(CharacterWidget::SlotPitch - 20) / native);
        const float Sb = S * fit;
        scaleNode(box, Sb);
        const float size = (std::max)(24.f, (std::min)(56.f, native * fit));
        float sx = 0.f, sy = 0.f;
        CharacterWidget::slotPlace(i, size, sx, sy);
        plasma::Transformation *transformation = box->transformation();
        const plasma::Vector<2, float> pivot = transformation->m_pivot.value();
        const float tx = std::floor(x + sx * S + .5f), ty = std::floor(y + sy * S + .5f);
        transformation->m_translation =
            plasma::Vector<2, float>(tx - pivot[0] - Sb * (lo[0] - pivot[0]), ty - pivot[1] - Sb * (lo[1] - pivot[1]));
        transformation->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
    }
}

inline void arrange(GameController &g, bool force = false)
{
    if (!g.m_inventoryNode || !g.m_characterWidget || !g.m_characterWidget->getParentWidget() || !g.m_tradePanel ||
        !g.m_craftingNode || !g.m_blueprintNode)
        return;
    State &s = state();
    const int W = g.m_windowWidth, H = g.m_windowHeight;
    const bool title = g.m_startScreen && g.m_startScreen->isVisible();
    const bool bag = g.m_inventoryNode->isVisible();
    const bool trade = g.m_tradePanel->isVisible();
    const bool craft = g.m_craftingNode->isVisible();
    const bool enchant = g.m_enchantPanel && g.m_enchantPanel->isVisible();
    const bool adapt = g.m_adaptionPanel && g.m_adaptionPanel->isVisible();
    const bool voxel = g.m_voxelPanel && g.m_voxelPanel->isVisible();
    const bool skills = g.m_skillsOpen;
    const unsigned open = (bag ? 1u : 0u) | (trade ? 2u : 0u) | (craft ? 4u : 0u) | (enchant ? 8u : 0u) |
                          (adapt ? 16u : 0u) | (voxel ? 32u : 0u) | (skills ? 64u : 0u) | (ui_style::vanilla() ? 128u : 0u) | (title ? 256u : 0u);
    if (!force && W == s.width && H == s.height && open == s.open)
        return;
    s.width = W;
    s.height = H;
    s.open = open;
    listInsets(g);
    plasma::Node *sheet = g.m_characterWidget->getParentWidget()->getNode();
    // Alpha's inventory hangs above the character, with a freestanding
    // stats panel, two facing equipment columns, and a work panel on the left.
    g.m_craftingWidget->m_verticalTabs = !ui_style::vanilla();
    if (ui_style::vanilla()) {
        const bool work = craft || trade || enchant || adapt || voxel;
        const float leftWidth = voxel ? float(BenchWidth) : work ? 350.f : 260.f;
        const auto layout = alpha_layout::spread(float(W), float(H), leftWidth, enchant || adapt);
        const float S = (bag || work) && !skills && !title ? layout.scale : alpha_layout::menuScale(float(W),float(H));
        skin::state().scale = skin::state().k = S;
        for (InventoryWidget *grid : {g.m_inventoryWidget, g.m_tradeWidget, g.m_craftingWidget}) {
            grid->m_footer = 0;
            grid->m_trackTop = grid->m_trackBottom = 35;
        }
        g.m_inventoryWidget->m_footer = BagFooter;
        g.m_inventoryWidget->m_trackBottom += BagFooter;
        g.m_tradeWidget->m_trackTop = 60; // clear the Smithy and Wares controls
        g.m_tradeWidget->m_footer = VendorFooter;
        g.m_tradeWidget->m_trackBottom += VendorFooter;
        const float top = layout.top, side = layout.side, bagX = layout.bagX;
        sizePanel(g.m_inventoryNode, alpha_layout::BagWidth*S, alpha_layout::BagHeight*S, g.m_inventoryWidget);
        placePanel(g.m_inventoryNode, bagX, top);
        sizePanel(sheet, 260.f*S, 206.f*S, g.m_characterWidget);
        placePanel(sheet, (std::min)(20.f*S,side), top + 285.f*S);
        s.sheet = bag && !voxel && !skills;
        sizePanel(g.m_systemPanel, 150.f*S, 120.f*S, g.m_systemWidget);
        sizePanel(g.m_optionsPanel, 460.f*S, 616.f*S, g.m_optionsWidget);
        for (auto *panel : {g.m_systemPanel, g.m_optionsPanel})
            placePanel(panel, (W-widthOf(panel))*.5f, (H-heightOf(panel))*.5f);
        sizePanel(g.m_tradePanel, 350.f*S, 568.f*S, g.m_tradeWidget);
        sizePanel(g.m_craftingNode, 350.f*S, 285.f*S, g.m_craftingWidget);
        sizePanel(g.m_blueprintNode, 350.f*S, 330.f*S, g.m_blueprintPreview);
        sizePanel(g.m_voxelPanel, BenchWidth*S, BenchHeight*S, g.m_voxelWidget);
        for (auto *panel : {g.m_tradePanel, g.m_craftingNode, g.m_enchantPanel, g.m_adaptionPanel, g.m_voxelPanel})
            placePanel(panel, side, (std::max)(4.f,(std::min)(top, H-heightOf(panel)-8.f)));
        placePanel(g.m_blueprintNode, side, top + 295.f*S);
        placePanel(g.m_skillPanel, (W-300.f)*.5f, (H-460.f)*.5f);
        for (int i=0; i<int(g.m_equipmentBoxes.size()); ++i) {
            auto *box = g.m_equipmentBoxes[i];
            auto *shape = box ? box->getShape() : nullptr;
            if (!shape) continue;
            const auto lo = shape->getMinimum(), hi = shape->getMaximum();
            const float fit = (std::min)(1.f, 51.f / (std::max)(1.f,hi[1]-lo[1]))*S;
            scaleNode(box, fit);
            auto *t = box->transformation();
            const auto pivot = t->m_pivot.value();
            const float tx = bagX + (i%2 ? alpha_layout::BagWidth*S - (hi[0]-lo[0])*fit : 0.f);
            const float ty = top + (alpha_layout::EquipmentTop + (i/2)*alpha_layout::SlotPitch)*S;
            t->m_translation = plasma::Vector<2,float>(
                std::round(tx) - pivot[0] - fit*(lo[0]-pivot[0]), std::round(ty) - pivot[1] - fit*(lo[1]-pivot[1]));
            t->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
        }
        return;
    }
    // The lists' widths at 1x (their cells' template widths).
    const float tradeWidth = (float)(std::max)(300, g.m_tradeWidget->m_baseCellWidth + 50);
    const float listWidth = (float)(std::max)(280, g.m_craftingWidget->m_baseCellWidth + 50);
    const float S = scaleFor(W, H, (float)RailWidth + listWidth + 8.f + (float)DetailWidth + (float)PageGap + (float)BagWidth);
    skin::state().scale = S;
    // Nova's pages, the pause menu and the options are sized at the menus' scale (their widgets
    // lay out at skin::state().scale); Alpha's skill, identifier and adapter panels keep
    // their sizes.
    sizePanel(sheet, CharacterWidget::SheetWidth * S, PageHeight * S, g.m_characterWidget);
    sizePanel(g.m_inventoryNode, BagWidth * S, PageHeight * S, g.m_inventoryWidget);
    sizePanel(g.m_tradePanel, tradeWidth * S, PageHeight * S, g.m_tradeWidget);
    sizePanel(g.m_systemPanel, 260.f * S, 262.f * S, g.m_systemWidget);
    // 2.2.9: 496 tall (was 470) for the options' Bloom row; 2.2.16: 574 for the Graphics, Shadows and
    // Particle effects rows; 2.2.17: 590, the action row of its own under the rows (OptionsWidget); patch 757:
    // 616 for the Interface row.
    sizePanel(g.m_optionsPanel, 460.f * S, 616.f * S, g.m_optionsWidget);
    // 2.2.15: the customization bench lays out at the menus' scale too (Alpha's 400 x 624 panel was
    // fixed in pixels).
    sizePanel(g.m_voxelPanel, (float)BenchWidth * S, (float)BenchHeight * S, g.m_voxelWidget);

    // The pause menu and the options, centred.
    for (plasma::Node *centred : {g.m_systemPanel, g.m_optionsPanel})
        if (centred)
            placePanel(centred, ((float)W - widthOf(centred)) * .5f, ((float)H - heightOf(centred)) * .5f);

    // The vertical band between the top of the screen and the HUD.
    const float room = (float)(H - TopRoom - HudRoom);
    const float top = (float)TopRoom + (std::max)(0.f, (room - (float)(PageHeight + TabRoom) * S) * .5f) + (float)TabRoom * S;

    // The left page: the screen open with (or without) the bag.
    enum { None, Trade, Craft, Enchant, Adapt, Voxel, Skills } context = None;
    if (trade) context = Trade;
    else if (craft) context = Craft;
    else if (enchant) context = Enchant;
    else if (adapt) context = Adapt;
    else if (voxel) context = Voxel;
    else if (skills) context = Skills;
    plasma::Node *panel = nullptr;
    switch (context) {
    case Trade: panel = g.m_tradePanel; break;
    case Enchant: panel = g.m_enchantPanel; break;
    case Adapt: panel = g.m_adaptionPanel; break;
    case Voxel: panel = g.m_voxelPanel; break;
    case Skills: panel = g.m_skillPanel; break;
    default: break;
    }
    // On-screen widths (window pixels). Crafting side by side: the rail, the list and the detail;
    // stacked: the detail under the list.
    const float gap = (float)PageGap * S, bagWidth = (float)BagWidth * S, sheetWidth = (float)CharacterWidget::SheetWidth * S;
    const float craftWide = ((float)RailWidth + listWidth + 8.f + (float)DetailWidth) * S;
    const float craftTall = ((float)RailWidth + (std::max)(listWidth, (float)DetailWidth)) * S;
    float contextWidth = 0.f;
    bool stacked = false;
    if (context == Craft) {
        const float rowWidth = craftWide + (bag ? gap + bagWidth : 0.f);
        stacked = rowWidth > (float)W - 20.f;
        contextWidth = stacked ? craftTall : craftWide;
    } else if (context == Trade) {
        contextWidth = tradeWidth * S;
    } else if (panel) {
        contextWidth = widthOf(panel);
    }
    bool withSheet = false;
    float rowWidth = 0.f;
    if (bag) {
        if (context == None) {
            withSheet = true;
            rowWidth = sheetWidth + gap + bagWidth;
        } else {
            rowWidth = contextWidth + gap + bagWidth;
            withSheet = context!=Voxel && rowWidth + gap + sheetWidth + 40.f <= (float)W;
            if (withSheet) rowWidth += gap + sheetWidth;
        }
    } else {
        rowWidth = contextWidth;
    }
    s.sheet = bag && withSheet;
    float x = (std::max)(10.f, ((float)W - rowWidth) * .5f);

    const bool benchBag=bag && context==Voxel;
    if(benchBag){
        placePanel(g.m_inventoryNode,x,top);
        x+=bagWidth+gap;
    }
    if (withSheet) {
        placePanel(sheet, x, top);
        placeSlots(g, x, top, S);
        x += sheetWidth + gap;
    }
    if (context == Craft) {
        const float listHeight = stacked ? (float)(PageHeight - 200) : (float)PageHeight;
        const float detailHeight = stacked ? 300.f : (float)PageHeight;
        sizePanel(g.m_craftingNode, listWidth * S, listHeight * S, g.m_craftingWidget);
        sizePanel(g.m_blueprintNode, DetailWidth * S, detailHeight * S, g.m_blueprintPreview);
        float craftTop = top;
        if (stacked) {
            const float tall = (listHeight + 10.f + detailHeight) * S;
            craftTop = (std::max)(10.f, (float)TopRoom + (room - tall) * .5f);
        }
        const float listX = x + (float)RailWidth * S;
        placePanel(g.m_craftingNode, listX, craftTop);
        if (stacked)
            placePanel(g.m_blueprintNode, listX + (listWidth - (float)DetailWidth) * .5f * S, craftTop + (listHeight + 10.f) * S);
        else
            placePanel(g.m_blueprintNode, listX + (listWidth + 8.f) * S, craftTop);
        x += contextWidth + gap;
    } else if (panel) {
        const bool scaled = panel == g.m_tradePanel || panel == g.m_voxelPanel;
        float panelTop = scaled ? top : top - (float)TabRoom * S + (float)TabRoom;
        const float tall = heightOf(panel);
        if (tall > (float)H - (float)HudRoom - panelTop)
            panelTop = (std::max)(10.f, (float)H - (float)HudRoom - tall);
        placePanel(panel, x, panelTop);
        x += contextWidth + gap;
    }
    if (!benchBag && (bag || !panel))
        placePanel(g.m_inventoryNode, x, top);
    // Screens that are not open keep a sensible place for their first frame.
    if (context != Craft) {
        sizePanel(g.m_craftingNode, listWidth * S, PageHeight * S, g.m_craftingWidget);
        sizePanel(g.m_blueprintNode, DetailWidth * S, PageHeight * S, g.m_blueprintPreview);
        const float alone = ((float)W - craftWide) * .5f + (float)RailWidth * S;
        placePanel(g.m_craftingNode, alone, top);
        placePanel(g.m_blueprintNode, alone + (listWidth + 8.f) * S, top);
    }
    if (context != Trade)
        placePanel(g.m_tradePanel, ((float)W - tradeWidth * S) * .5f, top);
    if (!withSheet) {
        const float alone = ((float)W - sheetWidth - gap - bagWidth) * .5f;
        placePanel(sheet, alone, top);
        placeSlots(g, alone, top, S);
    }
}
}
}
