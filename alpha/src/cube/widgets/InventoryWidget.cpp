// InventoryWidget displays inventory, crafting and vendor pages.
#include "cube/widgets/InventoryWidget.h"
#include "cube/GearLevel.h"
#include "cube/CoinDrop.h"
#include "cube/Gamepad.h" // 2.2.224
#include "cube/GameController.h"
#include "plasma/Node.h"
#include "plasma/Display.h"
#include "plasma/Engine.h"
#include "plasma/Transformation.h"
#include "plasma/FontEngine.h"
#include "plasma/Font.h"
#include "plasma/ScalableFont.h"
#include "cube/Creature.h"
#include "cube/TravelRemedies.h"
#include "cube/CampfireRest.h" // 2.2.39: the well-rested state in the Items title
#include "cube/CookingMeal.h" // 2.2.223: a cooking pot meal in the Items title
#include "cube/Elixirs.h" // patch 748: a brewed potion at work in the Items title
#include "cube/CubeShader.h"
#include "cube/SoundIds.h"
#include "cube/NovaSkin.h"
#include "cube/RecipeLore.h"
#include "cube/SkillTree.h"
#include "cube/SmithTempers.h"
#include "../BenchWorn.h"
#include <algorithm>
#include <string>
#include <iostream>
#include <sstream>
#include <math.h>
namespace cube {

// The grid's layout (anonymous: this file's own), in pixels at 1x: the cells start 10 pixels in
// and 40 down (under the header strip), 5 apart; the scroll track's insets are the widget's own.
// 2.2.8: everything is laid out at the menus' scale (skin::state().scale, NovaMenuLayout.h),
// m_cellWidth / m_cellHeight included.
namespace {
enum {
    DefaultCellSize = 40
};
float UiScale() { return skin::state().scale; }
float GridLeft() { return 10.f * UiScale(); }
float GridTop() { return 40.f * UiScale(); }
float CellGap() { return 5.f * UiScale(); }
}

InventoryWidget::InventoryWidget(GameController *game, int viewMode, plasma::Node *node, plasma::Node *cellTemplate,
                                 plasma::Node *upButton, plasma::Node *downButton, plasma::Node *scrollButton,
                                 plasma::Node *selectionFrame)
    : Widget(game->m_engine, node),
      m_inventory(0),
      m_game(game),
      m_cellTemplate(cellTemplate),
      m_selectionFrame(selectionFrame),
      m_upButton(upButton),
      m_downButton(downButton),
      m_scrollButton(scrollButton),
      m_hoveredCell(-1, -1),
      m_selectedCell(0, 0),
      m_viewMode(viewMode),
      m_rowCount(1),
      m_cellWidth(DefaultCellSize),
      m_cellHeight(DefaultCellSize),
      m_hoveredTab(-1),
      m_tabIndex(0)
{
    if (m_selectionFrame) {
        m_selectionFrame = m_selectionFrame->instance(node);
        m_selectionFrame->setTransformation(m_selectionFrame->m_transformation->clone());
        m_selectionFrame->setDisplay(m_selectionFrame->m_display->clone());
        m_selectionFrame->setVisible(false);
    }
    if (m_upButton) {
        m_upButton = m_upButton->instance(node);
        m_upButton->setTransformation(m_upButton->m_transformation->clone());
        m_upButton->setDisplay(m_upButton->m_display->clone());
        m_upButton->connectWidget(L"upbutton", plasma::WIDGET_EVENT_POINTER_PRESSED, this, &InventoryWidget::scrollUp,
                                  true);
    }
    if (m_downButton) {
        m_downButton = m_downButton->instance(node);
        m_downButton->setTransformation(m_downButton->m_transformation->clone());
        m_downButton->setDisplay(m_downButton->m_display->clone());
        m_downButton->connectWidget(L"downbutton", plasma::WIDGET_EVENT_POINTER_PRESSED, this,
                                    &InventoryWidget::scrollDown, true);
    }
    if (m_scrollButton) {
        m_scrollButton = m_scrollButton->instance(node);
        m_scrollButton->setTransformation(m_scrollButton->m_transformation->clone());
        m_scrollButton->setDisplay(m_scrollButton->m_display->clone());
        m_scrollButton->connectWidget(L"scrollbutton", plasma::WIDGET_EVENT_POINTER_MOVED, this,
                                      &InventoryWidget::dragScrollButton, true);
    }
    if (m_cellTemplate) {
        m_cellWidth = m_baseCellWidth = static_cast<int>(m_cellTemplate->widget()->viewWidth());
        m_cellHeight = m_baseCellHeight = static_cast<int>(m_cellTemplate->widget()->getViewHeight());
    }
}

// The open bag, crafting list or vendor (2.2.6 layout): the items of the shown tab turning in
// their cells (larger under the pointer, black while a stack is negative); the header strip's
// title at the left (11 px) with a note at the right (the bag's and the list's counts, or a town
// smith's Smithy / Wares section tabs); each stack's count; the names (in their text colour) of
// recipes and wares with the vendor's price in coins; the footer: the bag's purse (platinum at
// the left, gold, silver and copper at the right), or the vendor's deal line (the purse, and what
// a right-click on the hovered ware or bag item would buy or sell, for how much); the scroll
// buttons and tabs, and the stack the pointer carries. The cards, wells and rows under them are
// the skin's (NovaSkin.h).
void InventoryWidget::draw()
{
    if (!m_inventory)
        return;
    updateRows();
    m_hoveredCell = plasma::Vector<2, int>(-1, -1);
    m_emptyWell = -1;
    m_pageEnd = 0;
    m_hoveredTab = -1;
    plasma::Vector<2, float> position = getContentPosition();
    skin::useEngine(m_engine);
    // The panel is drawn at the menus' scale (NovaMenuLayout.h): local layout times k in window
    // pixels for the 3D items, and the pointer back in local units.
    const float k = UiScale();
    const plasma::Vector<2, float> local = getPointerOffset();
    const bool buttonDown = m_engine->isButtonDown(plasma::MOUSE_BUTTON_LEFT);
    const bool clicked = buttonDown && !m_wasDown;
    m_wasDown = buttonDown;
    const float pitchX = m_cellWidth + CellGap(), pitchY = m_cellHeight + CellGap();
    if (m_tabIndex < (int)m_inventory->m_inventoryTabs.size()) {
        m_game->m_device->SetRenderState(D3DRS_ZENABLE, TRUE);
        plasma::Vector<4, float> lightPositions[16];
        plasma::Vector<3, float> lightColors[16];
        for (int i = 0; i < 16; i++) {
            lightPositions[i] = plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f);
            lightColors[i] = plasma::Vector<3, float>(0.0f, 0.0f, 0.0f);
        }
        m_game->m_shader->apply();
        m_game->m_shader->setPointLights(lightPositions, lightColors);
        const int columns = gridColumns();
        const int rows = gridRows();
        const int first = columns * m_scrollRows[m_tabIndex];
        int end = rows * columns + first;
        m_pageEnd = end-(bench::showingKit(*this,*m_game)?2*columns:0);
        if (m_viewMode == InventoryViewBag && m_inventory->m_cursor.quantity > 0) {
            const auto pointer = m_engine->getPointer();
            const float x = pointer[0] - position[0] - GridLeft();
            const float y = pointer[1] - position[1] - GridTop();
            if (x >= 0 && y >= 0 && x < pitchX * columns && y < pitchY * rows) {
                const int col = int(x / pitchX), row = int(y / pitchY);
                const int cell = first + row * columns + col;
                if (x - col * pitchX < m_cellWidth && y - row * pitchY < m_cellHeight &&
                    cell >= shownCount()) m_emptyWell = cell-(bench::showingKit(*this,*m_game)?2*columns:0);
            }
        }
        if (end > shownCount())
            end = shownCount();
        auto &tab = m_inventory->m_inventoryTabs[m_tabIndex];
        for (int slot = first; slot < end; slot++) {
            const int i = shownIndex(slot);
            if (i < 0 || i >= (int)tab.size())
                continue;
            const int index = slot - first;
            const float x = position[0] + pitchX * (index % columns) + GridLeft();
            const float y = position[1] + pitchY * (index / columns) + GridTop();
            float scale = 0.03f * k;
            plasma::Vector<2, float> pointer = m_engine->getPointer();
            // 2.2.39: the hovered item pops up to its hover size with a small overshoot and wobbles once
            // before it settles (it grew at once before).
            plasma::Vector<3, float> turn = m_game->m_previewRotation;
            const bool over = pointer[0] >= x && m_cellWidth + x > pointer[0] && pointer[1] >= y && m_cellHeight + y > pointer[1];
            const float hovered = skin::hoverFor(this, m_tabIndex * 4096 + i, over);
            if (over) {
                m_hoveredCell = plasma::Vector<2, int>(m_tabIndex, i);
                scale *= ui_style::vanilla() ? 1.5f : 1.f + .5f * skin::wobblePop(hovered);
                turn[1] += skin::wobbleTilt(hovered);
            }
            if (tab[i].quantity != 0 || m_viewMode == InventoryViewCrafting || m_viewMode == InventoryViewVendor) {
                m_game->m_shader->setMaterialColor(tab[i].quantity >= 0
                                                       ? plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f)
                                                       : plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 1.0f));
                Item *item = &tab[i].item;
                if (item->category == ItemCategoryRing)
                    scale *= 0.75f;
                const float half = m_cellHeight * .5f;
                m_game->drawItem(x + half, y + half, turn, scale, item, 0.0f);
            }
        }
        m_game->m_device->SetRenderState(D3DRS_ZENABLE, FALSE);

        const bool kit=bench::showingKit(*this,*m_game);
        if(kit){
            const auto worn=bench::wornPieces(m_game->m_player->m_entityData.equipment);
            const int hot=bench::kitCell(local[0],local[1],k);
            const float kitWidth=pitchX*columns;
            const float bottom=GridTop()+pitchY*2;
            skin::fill(8*k,32*k,kitWidth+2*k,bottom-33*k,skin::rgba(.078f,.094f,.132f));
            skin::section(L"EQUIPPED",11*k,47*k,kitWidth-5*k,false);
            for(int i=0;i<11;++i){
                skin::Rect cell{(10+i*37)*k,54*k,34*k,34*k};
                const bool present=worn[i] && worn[i]->category;
                skin::well(cell,hot==i,present?int(worn[i]->rarity):-1,!present);
                if(present && m_game->m_voxelWidget->m_item==worn[i])
                    skin::outline(cell,skin::kr(4),skin::pal::accent);
            }
            if(hot>=0 && worn[hot] && worn[hot]->category){
                auto name=m_game->m_world.createItemName(*worn[hot]);
                float size=std::min(9.f,9.f*(kitWidth-12*k)/std::max(1.f,skin::textWidth(name,9.f)));
                skin::text(name,11*k,103*k,size,skin::pal::ink);
            }
            skin::section(L"IN BAG",11*k,bottom-9*k,kitWidth-5*k,false);
            skin::flush(false);
            m_game->m_device->SetRenderState(D3DRS_ZENABLE,TRUE);
            m_game->m_shader->apply();
            m_game->m_shader->setMaterialColor({1.f,1.f,1.f,1.f});
            for(int i=0;i<11;++i)if(worn[i] && worn[i]->category)
                m_game->drawItem(position[0]+(27+37*i)*k,position[1]+71*k,m_game->m_previewRotation,
                                 (i==hot?.021f:.018f)*k,worn[i],0.f);
            m_game->m_device->SetRenderState(D3DRS_ZENABLE,FALSE);
        }
        // The header: the title at the left.
        const bool alpha=ui_style::vanilla();
        float titleSize = alpha ? 12.f : 11.f;
        std::wstring title;
        switch (m_viewMode) {
        case InventoryViewBag:
            switch (m_tabIndex) {
            case InventoryTabEquipment:
                title = L"Equipment";
                break;
            case InventoryTabGeneral: {
                const Creature *owner = m_game->m_player;
                std::wstring effects;
                if (owner && m_inventory == &owner->m_inventory && owner->m_doseMs > 0) {
                    const auto left = (std::clamp)(owner->m_doseDeadline - remedies::steadyMilliseconds(), 0LL,
                                                   static_cast<long long>(owner->m_doseMs));
                    effects = remedies::currentBenefits(owner->m_doseIndex, static_cast<int>(left));
                }
                // Patch 748: with no remedy working, the brewed potions at work and their time (Elixirs.h).
                if (effects.empty() && owner && m_inventory == &owner->m_inventory)
                    effects = elixir::benefitText(*owner);
                // 2.2.223: with no remedy working, a cooking pot's meal shows here (CookingMeal.h).
                if (effects.empty() && owner && m_inventory == &owner->m_inventory && owner->m_mealMs > 0) {
                    cooking::Dish meal;
                    if (cooking::meal(*owner, meal)) {
                        const auto left = (std::clamp)(owner->m_mealDeadline - remedies::steadyMilliseconds(), 0LL,
                                                       static_cast<long long>(owner->m_mealMs));
                        effects = cooking::benefitText(meal, static_cast<int>(left));
                    }
                }
                // 2.2.39: with no remedy working, a fireside rest's comfort shows here instead.
                if (effects.empty() && owner && m_inventory == &owner->m_inventory)
                    effects = campfire::benefitText(campfire::steadyNow());
                title = effects.empty() ? L"Items" : effects;
                break;
            }
            case InventoryTabMaterials:
                title = L"Ingredients";
                break;
            case InventoryTabQuest:
                title = L"Quest Items";
                break;
            default:
                title = L"Pets";
                break;
            }
            break;
        case InventoryViewEquipment:
            title = L"Equipment";
            break;
        case InventoryViewCrafting:
            switch (m_tabIndex) {
            case CraftingTabWeapons: title = L"Weapons"; break;
            case CraftingTabArmor: title = L"Armor"; break;
            case CraftingTabAmulets: title = L"Amulets"; break;
            case CraftingTabCooking: title = L"Cooking"; break;
            case CraftingTabAlchemy: title = L"Alchemy"; break;
            default: title = L"Formulas"; break;
            }
            break;
        case InventoryViewVendor:
            if (m_tabIndex == VendorTabBuyback)
                title = L"Buy back";
            else if (m_section == SectionForge)
                title = L"Smithy";
            else
                title = L"Wares";
            break;
        }
        // Long titles (the remedies' effects) shrink to leave room for the header's note.
        {
            const float width = skin::textWidth(title, titleSize);
            const float space = (std::max)(40.f * k, viewWidth() - (m_viewMode == InventoryViewVendor && m_forgeCount ? 170.f : 96.f) * k);
            if (width > space)
                titleSize *= space / width;
        }
        skin::text(title, (alpha?15.f:14.f)*k, (alpha?25.f:21.f)*k, titleSize, skin::rgba(1.f, 1.f, 1.f), 0, false, alpha?3.f:2.f);

        // The header's note at the right: how many things the list holds; a smith's sections.
        if (m_viewMode == InventoryViewVendor && m_forgeCount > 0) {
            const wchar_t *labels[2] = {L"Smithy", L"Wares"};
            const int sections[2] = {SectionForge, SectionWares};
            for (int t = 0; t < 2; ++t) {
                const skin::Rect q{viewWidth() - (14.f + 64.f * (2 - t) + 4.f * (1 - t)) * k, 5.f * k, 64.f * k, 20.f * k};
                const bool over = local[0] >= q.x && local[0] < q.r() && local[1] >= q.y && local[1] < q.b();
                if (over && clicked && m_vendorChoice != sections[t]) {
                    m_vendorChoice = sections[t];
                    if (m_tabIndex < (int)m_scrollRows.size())
                        m_scrollRows[m_tabIndex] = 0;
                    m_selectedCell = plasma::Vector<2, int>(-1, -1);
                    updateRows();
                    updateScrollButton();
                    m_game->playSound(SoundMenuTab);
                }
                skin::textTab(q, labels[t], m_section == sections[t], over, false);
            }
        } else if (!ui_style::vanilla()) {
            int held = 0;
            for (int slot = 0; slot < (kit?int(tab.size()):shownCount()); ++slot) {
                const int i = kit?slot:shownIndex(slot);
                if (i >= 0 && i < (int)tab.size() && tab[i].item.category != ItemCategoryNone &&
                    (tab[i].quantity != 0 || m_viewMode != InventoryViewBag))
                    ++held;
            }
            std::wstring note = std::to_wstring(held);
            switch (m_viewMode) {
            case InventoryViewCrafting: note += held == 1 ? L" recipe" : L" recipes"; break;
            case InventoryViewVendor: note += held == 1 ? L" ware" : L" wares"; break;
            default: note += held == 1 ? L" item" : L" items"; break;
            }
            if (m_viewMode == InventoryViewBag && m_hoveredCell[1] >= 0) {
                const auto &slot = tab[m_hoveredCell[1]];
                const auto &cursor = m_inventory->m_cursor;
                if (!cursor.quantity && slot.quantity > 1 && slot.item.isStackable())
                    note = gamepad::hint(L"Shift-click splits", L"LB + A splits");
                else if (cursor.quantity && m_inventory->itemTab(cursor.item) == m_tabIndex && cursor.item.isStackable() &&
                         (!slot.quantity || (slot.quantity < (std::numeric_limits<int>::max)() && slot.item == cursor.item)))
                    note = gamepad::hint(L"Shift-click places one", L"LB + A places one");
            }
            if (m_emptyWell >= 0 && m_inventory->itemTab(m_inventory->m_cursor.item) == m_tabIndex &&
                m_inventory->m_cursor.item.isStackable()) note = gamepad::hint(L"Shift-click places one", L"LB + A places one");
            skin::text(note, viewWidth() - 14.f * k, 20.f * k, 9.f, skin::pal::muted, 2, false, 2.f);
        }

        // The footer: the bag's purse.
        if (m_viewMode == InventoryViewBag && m_footer > 0) {
            const float y = getViewHeight() - (alpha?9.f:13.f)*k;
            auto &choice=coin_drop::panel();
            const int balance=m_inventory->m_copperBalance;
            const bool enabled=m_game->m_player && m_inventory==&m_game->m_player->m_inventory &&
                !m_inventory->m_cursor.quantity && m_game->m_player->m_entityData.hp>0.f;
            if(!enabled)choice={};
            auto button=[&](float x,float width,const std::wstring &label,bool active=true) {
                const float fit=alpha?0.90f:1.f;
                const skin::Rect q{x*k*fit,y-(alpha?13.f:14.f)*k,width*k*fit,(alpha?18.f:20.f)*k};
                const bool over=active && local[0]>=q.x && local[0]<q.r() && local[1]>=q.y && local[1]<q.b();
                skin::textTab(q,label,false,over,false);
                return over && clicked;
            };
            if(!choice.open) {
                skin::coins(balance,viewWidth()-18.f*k,y,10.f,false,true);
                const auto platinum = std::to_wstring(m_inventory->m_platinumCoins)+L" platinum";
                skin::text(platinum,18.f*k,y,skin::fitSize(platinum,10.f,123.f*k),
                           skin::rgba(.86f,.70f,1.f),0,false,2.f);
                if(button(162,98,L"Drop coins",enabled && balance>0)) {
                    choice.open=true;
                    m_game->playSound(SoundMenuTab);
                }
            } else {
                static const wchar_t *names[]={L"Copper",L"Silver",L"Gold"};
                if(button(12,84,names[choice.metal])) {
                    choice.metal=(choice.metal+1)%3;
                    choice.count=1;
                }
                if(button(100,26,L"-"))choice.adjust(balance,-1);
                if(button(130,30,L"+"))choice.adjust(balance,1);
                if(button(164,40,L"+10"))choice.adjust(balance,10);
                if(button(208,48,L"+100"))choice.adjust(balance,100);
                if(button(260,100,choice.payable(balance)?L"Drop "+std::to_wstring(choice.count):L"Too little",
                          choice.payable(balance))) {
                    // The network worker drains this queue under the region lock.
                    m_game->m_world.enterRegions();
                    coin_drop::pay(choice,m_inventory->m_copperBalance,m_game->m_player->m_interactions);
                    m_game->m_world.leaveRegions();
                }
                if(button(364,68,L"Cancel"))choice={};
            }
        }
        // The vendor's deal line: the purse, and what a right-click would buy or sell.
        if (m_viewMode == InventoryViewVendor && m_footer > 0 && m_game->m_player) {
            const Inventory &purse = m_game->m_player->m_inventory;
            const float top = getViewHeight() - (float(m_footer) - 2.f) * k;
            skin::text(L"Your purse", 18.f * k, top + 17.f * k, 9.f, skin::pal::muted, 0, false, 2.f);
            skin::coins(purse.m_copperBalance, viewWidth() - 18.f * k, top + 17.f * k, 10.f, false, true);
            const float y = top + 39.f * k;
            const Item *ware = nullptr;
            int wareIndex = -1;
            if (m_hoveredCell[0] == m_tabIndex && m_hoveredCell[1] >= 0 && m_hoveredCell[1] < (int)tab.size() &&
                tab[m_hoveredCell[1]].item.category != ItemCategoryNone) {
                ware = &tab[m_hoveredCell[1]].item;
                wareIndex = m_hoveredCell[1];
            }
            const Item *sale = nullptr;
            if (!ware && m_game->m_inventoryWidget && m_game->m_inventoryNode->isVisible()) {
                const auto cell = m_game->getHoveredSlot();
                if (cell[0] >= 0 && cell[1] >= 0)
                    sale = &m_game->m_player->m_inventory.m_inventoryTabs[cell[0]][cell[1]].item;
                else if(const auto *worn=m_game->getHoveredEquipment();worn && worn->category!=ItemCategoryNone)
                    sale=worn;
            }
            if (ware) {
                const int price = m_game->vendorQuote(ware, wareIndex);
                const bool afford = purse.m_copperBalance >= price;
                const wchar_t *verb = m_tabIndex == VendorTabBuyback ? gamepad::hint(L"Right-click to buy back", L"X to buy back")
                                      : m_section == SectionForge   ? gamepad::hint(L"Right-click to order", L"X to order")
                                                                    : gamepad::hint(L"Right-click to buy", L"X to buy");
                skin::text(afford ? std::wstring(verb) : std::wstring(L"Not enough coins"), 18.f * k, y, 9.f,
                           afford ? skin::rgba(1.f, 1.f, 1.f) : skin::pal::bad, 0, false, 2.f);
                if (price >= 0)
                    skin::coins(price, viewWidth() - 18.f * k, y, 10.f, false, false);
            } else if (sale) {
                skin::text(gamepad::hint(L"Right-click to sell", L"X to sell"), 18.f * k, y, 9.f, skin::pal::good, 0, false, 2.f);
                skin::coins(skill_tree::sellPrice(*m_game->m_player,*sale,sale->price()), viewWidth() - 18.f * k, y, 10.f, false, false);
            } else {
                const auto hint = gamepad::hint(L"Right-click a ware to buy, a bag item to sell", L"X on a ware buys it, on a bag item sells it");
                skin::text(hint, 18.f * k, y, skin::fitSize(hint,8.f,viewWidth()-36.f*k),
                           skin::pal::muted, 0, false, 1.5f);
            }
        }

        // The texts of the visible stacks.
        for (int slot = first; slot < end; slot++) {
            const int i = shownIndex(slot);
            if (i < 0 || i >= (int)tab.size())
                continue;
            int index = slot - first;
            int row = index / columns;
            int column = index % columns;
            ItemStack &stack = tab[i];
            // A stack's count.
            if (stack.item.category && stack.item.isStackable() && stack.quantity > 0) {
                std::wstringstream count;
                count << stack.quantity << std::endl;
                m_engine->getFontEngine()->renderText(
                    L"resource1.dat", count.str(), 0.0f, 0.0f,
                    (pitchX * column + 6.f * k + m_cellWidth),
                    (pitchY * row + m_cellHeight + 37.f * k), 10.0f * k, 2.0f * k,
                    plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f).m_elements,
                    plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 1.0f).m_elements,
                    plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements, (1 << plasma::TEXT_RIGHT), -1.0f,
                    true);
                m_engine->getFontEngine()->renderText(
                    L"resource1.dat", count.str(), 0.0f, 0.0f,
                    (pitchX * column + 6.f * k + m_cellWidth),
                    (pitchY * row + m_cellHeight + 37.f * k), 10.0f * k, 0.0f,
                    plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f).m_elements,
                    plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements,
                    plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements, (1 << plasma::TEXT_RIGHT), -1.0f,
                    true);
            }
            // A crafting result: its count, name and power.
            if (stack.item.category && m_viewMode == InventoryViewCrafting) {
                std::wstringstream text;
                if (stack.quantity > 0) {
                    text << stack.quantity << std::endl;
                    m_engine->getFontEngine()->renderText(
                        L"resource1.dat", text.str(), 0.0f, 0.0f,
                        (pitchX * column + 6.f * k + m_cellWidth),
                        (pitchY * row + m_cellHeight + 37.f * k), 10.0f * k, 2.0f * k,
                        plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f).m_elements,
                        plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 1.0f).m_elements,
                        plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements, (1 << plasma::TEXT_RIGHT), -1.0f,
                        true);
                    m_engine->getFontEngine()->renderText(
                        L"resource1.dat", text.str(), 0.0f, 0.0f,
                        (pitchX * column + 6.f * k + m_cellWidth),
                        (pitchY * row + m_cellHeight + 37.f * k), 10.0f * k, 0.0f,
                        plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f).m_elements,
                        plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements,
                        plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements, (1 << plasma::TEXT_RIGHT), -1.0f,
                        true);
                }
                text.str(L"");
                text << m_game->m_world.createItemName(stack.item);
                text << gear_level::tag(stack.item);
                // 2.2.6 (RecipeLore.h): a recipe learnt this session glows with a warm outline
                // until the pointer rests on it once.
                const bool fresh = recipe_lore::isFresh(stack.item);
                if (fresh && m_hoveredCell[0] == m_tabIndex && m_hoveredCell[1] == i)
                    recipe_lore::seen(stack.item);
                const plasma::Vector<4, float> ring = fresh ? plasma::Vector<4, float>(0.78f, 0.55f, 0.16f, 1.0f)
                                                            : plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 1.0f);
                m_engine->getFontEngine()->renderText(
                    L"resource1.dat", text.str(), 0.0f, 0.0f,
                    (pitchX * column + 20.f * k + m_cellHeight),
                    (pitchY * row + 50.f * k), 10.0f * k, (fresh ? 3.0f : 2.0f) * k,
                    fresh ? ring.m_elements : plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f).m_elements,
                    ring.m_elements,
                    plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements, (1 << plasma::TEXT_WRAP),
                    (m_cellWidth - m_cellHeight - 20.f * k), true);
                m_engine->getFontEngine()->renderText(
                    L"resource1.dat", text.str(), 0.0f, 0.0f,
                    (pitchX * column + 20.f * k + m_cellHeight),
                    (pitchY * row + 50.f * k), 10.0f * k, 0.0f,
                    stack.item.textColor().m_elements, plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements,
                    plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements, (1 << plasma::TEXT_WRAP),
                    (m_cellWidth - m_cellHeight - 20.f * k), true);
            }
            // A vendor's ware: its name and level, and its price in coins at the row's bottom right
            // (a forge row's kind is written at its top right by the skin, so its name wraps sooner).
            if (stack.item.category && m_viewMode == InventoryViewVendor) {
                std::wstringstream text;
                text << m_game->m_world.createItemName(stack.item);
                text << gear_level::tag(stack.item);
                const float wrap = m_cellWidth - m_cellHeight - (20.f + (m_section == SectionForge ? 80.f : 0.f)) * k;
                m_engine->getFontEngine()->renderText(
                    L"resource1.dat", text.str(), 0.0f, 0.0f,
                    (pitchX * column + 20.f * k + m_cellHeight),
                    (pitchY * row + 50.f * k), 10.0f * k, 2.0f * k,
                    plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f).m_elements,
                    plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 1.0f).m_elements,
                    plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements, (1 << plasma::TEXT_WRAP),
                    wrap, true);
                m_engine->getFontEngine()->renderText(
                    L"resource1.dat", text.str(), 0.0f, 0.0f,
                    (pitchX * column + 20.f * k + m_cellHeight),
                    (pitchY * row + 50.f * k), 10.0f * k, 0.0f,
                    stack.item.textColor().m_elements, plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements,
                    plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements, (1 << plasma::TEXT_WRAP),
                    wrap, true);
                const int price = m_game->vendorQuote(&stack.item, i);
                if (price >= 0)
                    skin::coins(price, m_cellWidth + pitchX * column, pitchY * row + m_cellHeight + 36.f * k, 9.f,
                                false, false);
            }
        }

        // The scroll buttons, cyan under the pointer.
        if (m_upButton)
            m_upButton->display()->setFillColor(m_upButton->widget()->isPointerOver()
                                                    ? plasma::Vector<4, float>(0.0f, 1.0f, 1.0f, 1.0f)
                                                    : plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f));
        if (m_downButton)
            m_downButton->display()->setFillColor(m_downButton->widget()->isPointerOver()
                                                      ? plasma::Vector<4, float>(0.0f, 1.0f, 1.0f, 1.0f)
                                                      : plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f));
        if (m_scrollButton)
            m_scrollButton->display()->setFillColor(m_scrollButton->widget()->isPointerOver()
                                                        ? plasma::Vector<4, float>(0.0f, 1.0f, 1.0f, 1.0f)
                                                        : plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f));
    }

    // The tabs: grey unless shown or under the pointer; the frame cyan under the pointer, green on the
    // shown tab (the skin reads the frame's colour to draw the tab's state).
    int index = 0;
    for (std::list<plasma::Node *>::iterator it = m_tabNodes.begin(); it != m_tabNodes.end(); it++) {
        (*it)->display()->setFillColor(index == m_tabIndex || (*it)->widget()->isPointerOver()
                                           ? plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f)
                                           : plasma::Vector<4, float>(0.8f, 0.8f, 0.8f, 1.0f));
        (*it)->findNode(L"frame")->display()->setFillColor(
            (*it)->widget()->isPointerOver()
                ? plasma::Vector<4, float>(0.0f, 1.0f, 1.0f, 1.0f)
                : (index == m_tabIndex ? plasma::Vector<4, float>(0.0f, 1.0f, 0.0f, 1.0f)
                                       : plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f)));
        if ((*it)->widget()->isPointerOver())
            m_hoveredTab = index;
        index++;
    }

    // The stack the pointer carries.
}

bool InventoryWidget::contains(const plasma::Vector<2, float> &point)
{
    return point[0] >= 0.0f && point[1] >= 0.0f && point[0] < viewWidth() && point[1] < getViewHeight();
}

void InventoryWidget::scrollDown()
{
    if (m_inventory) {
        updateRows();
        if (m_tabIndex < static_cast<int>(m_scrollRows.size()) && m_scrollRows[m_tabIndex] < m_rowCount - 1) {
            ++m_scrollRows[m_tabIndex];
            updateSelection(false);
            updateScrollButton();
        }
    }
}

void InventoryWidget::selectHoveredTab()
{
    // Patch 712 (the player: "I can't open the buy back menu at shops"): a shop's shelf is often a single tab, and a
    // click on a tab past the inventory's last one was dropped, so the buy-back tab never opened. The shop
    // window always has both of its tabs.
    if (m_inventory && m_viewMode == InventoryViewVendor && m_hoveredTab == VendorTabBuyback &&
        int(m_inventory->m_inventoryTabs.size()) <= VendorTabBuyback)
        m_inventory->m_inventoryTabs.resize(VendorTabBuyback + 1);
    if (m_inventory && m_hoveredTab >= 0 && m_hoveredTab < int(m_inventory->m_inventoryTabs.size()) && m_tabIndex != m_hoveredTab) {
        m_tabIndex = m_hoveredTab;
        updateRows();
        if (m_inventory->m_inventoryTabs[m_tabIndex].empty() || m_tabIndex < 0 ||
            m_tabIndex >= static_cast<int>(m_scrollRows.size())) {
            m_selectedCell = plasma::Vector<2, int>(-1, -1);
        } else {
            m_selectedCell = plasma::Vector<2, int>(m_tabIndex, gridColumns() * m_scrollRows[m_tabIndex]);
        }
        updateSelection(false);
        updateScrollButton();
        m_game->playSound(SoundMenuTab);
        m_game->onChangeInventoryTab(this);
    }
}

void InventoryWidget::dragScrollButton()
{
    if (m_inventory && m_engine->isButtonDown(plasma::MOUSE_BUTTON_LEFT) && m_rowCount > 0) {
        const int trackTop = static_cast<int>(m_trackTop * UiScale());
        int trackHeight = static_cast<int>(getViewHeight() - (m_trackTop + m_trackBottom) * UiScale());
        int buttonHeight = trackHeight / m_rowCount;
        float top = m_scrollButton->widget()->getViewPosition()[1];
        int y = static_cast<int>(m_engine->getPointerDelta()[1] + top);
        if (y < trackTop)
            y = trackTop;
        int range = trackHeight - buttonHeight;
        if (y > range + trackTop)
            y = range + trackTop;
        if (range > 0)
            m_scrollRows[m_tabIndex] = (m_rowCount - 1) * (y - trackTop) / range;
        if (m_scrollRows[m_tabIndex] < 0)
            m_scrollRows[m_tabIndex] = 0;
        if (m_scrollRows[m_tabIndex] >= m_rowCount)
            m_scrollRows[m_tabIndex] = m_rowCount - 1;
        updateSelection(false);
        m_scrollButton->m_widget->moveTo(m_scrollButton->widget()->getViewPosition()[0], y, true);
    }
}

// The grid's columns: the cells from x 10, 5 apart, leaving the scroll column at the right.
int InventoryWidget::gridColumns()
{
    return (std::max)(1, static_cast<int>((viewWidth() - GridLeft()) / (m_cellWidth + CellGap())));
}

// The grid's rows: the cells from y 40 (under the header strip), 5 apart, above the footer.
int InventoryWidget::gridRows()
{
    return (std::max)(1, static_cast<int>((getViewHeight() - GridTop() - m_footer * UiScale() + .01f) / (m_cellHeight + CellGap())));
}

// A vendor's sections: at a town smith's stock (forge rows present) the list shows the chosen
// section, the smith's services first when a counter opens; otherwise every row.
void InventoryWidget::refreshSections()
{
    m_forgeFirst = m_forgeCount = 0;
    m_section = SectionAll;
    if (m_viewMode != InventoryViewVendor || !m_game || m_tabIndex != VendorTabStock)
        return;
    if (m_game->m_boundMerchantId != m_sectionMerchant) {
        m_sectionMerchant = m_game->m_boundMerchantId;
        m_vendorChoice = SectionForge;
    }
    size_t first = 0, count = 0;
    if (!smithy::forgeRows(*m_game, first, count) || count == 0)
        return;
    m_forgeFirst = static_cast<int>(first);
    m_forgeCount = static_cast<int>(count);
    m_section = m_vendorChoice;
}

int InventoryWidget::shownCount()
{
    if (!m_inventory || m_tabIndex < 0 || m_tabIndex >= static_cast<int>(m_inventory->m_inventoryTabs.size()))
        return 0;
    const int size = static_cast<int>(m_inventory->m_inventoryTabs[m_tabIndex].size());
    if (bench::showingKit(*this,*m_game))return size+2*gridColumns();
    if (m_section == SectionForge)
        return (std::min)(m_forgeCount, size);
    if (m_section == SectionWares)
        return (std::max)(0, size - m_forgeCount);
    return size;
}

int InventoryWidget::shownIndex(int slot)
{
    if(bench::showingKit(*this,*m_game)){
        const int cols=gridColumns();
        const int first=cols*m_scrollRows[m_tabIndex];
        return slot<first+2*cols?-1:slot-2*cols;
    }
    if (m_section == SectionForge)
        return m_forgeFirst + slot;
    if (m_section == SectionWares)
        return slot < m_forgeFirst ? slot : slot + m_forgeCount;
    return slot;
}

// The cells are made anew for the size; the selection frame follows its cell; the arrows stand
// at the scroll track's ends, 30 pixels from the right edge.
void InventoryWidget::resized()
{
    if (m_cellTemplate) {
        const float k = UiScale();
        m_cellWidth = static_cast<int>(m_baseCellWidth * k + .5f);
        m_cellHeight = static_cast<int>(m_baseCellHeight * k + .5f);
        updateRows();
        int columns = gridColumns();
        int rows = gridRows();
        std::list<plasma::Node *> oldCells;
        for (std::list<plasma::Node *>::iterator it = m_node->m_parent->m_children.begin();
             it != m_node->m_parent->m_children.end(); ++it) {
            if ((*it)->m_shape == m_cellTemplate->m_shape)
                oldCells.push_back(*it);
        }
        for (std::list<plasma::Node *>::iterator it = oldCells.begin(); it != oldCells.end(); ++it)
            m_engine->deleteNode(*it);
        for (int x = 0; x < columns; ++x) {
            for (int y = 0; y < rows; ++y) {
                plasma::Node *cell = m_cellTemplate->instance(0);
                cell->setTransformation(cell->m_transformation->clone());
                skin::fitLeaf(cell);
                m_node->m_parent->insertChild(cell, m_node);
                cell->m_widget->moveTo(x * (m_cellWidth + CellGap()) + GridLeft(),
                                       y * (m_cellHeight + CellGap()) + GridTop(), true);
            }
        }
        if (m_selectionFrame) {
            skin::fitLeaf(m_selectionFrame);
            if (m_tabIndex < static_cast<int>(m_scrollRows.size())) {
                m_selectionFrame->m_widget->moveTo(10.0f, 10.0f, true);
                m_selectionFrame->setVisible(true);
                updateSelection(false);
            } else {
                m_selectionFrame->setVisible(false);
            }
        }
        if (m_upButton) {
            skin::fitLeaf(m_upButton);
            plasma::Widget *widget = m_upButton->m_widget;
            widget->moveTo(viewWidth() - 30.0f * k, (m_trackTop - 24.0f) * k, true);
        }
        if (m_downButton) {
            skin::fitLeaf(m_downButton);
            plasma::Widget *widget = m_downButton->m_widget;
            widget->moveTo(viewWidth() - 30.0f * k, getViewHeight() - (m_trackBottom - 4.0f) * k, true);
        }
        if (m_scrollButton)
            skin::fitLeaf(m_scrollButton);
        placeTabs();
        updateScrollButton();
    }
}

void InventoryWidget::scrollUp()
{
    if (m_inventory) {
        updateRows();
        if (m_tabIndex < static_cast<int>(m_scrollRows.size()) && m_scrollRows[m_tabIndex] > 0) {
            --m_scrollRows[m_tabIndex];
            updateSelection(false);
            updateScrollButton();
        }
    }
}

// The tabs stand on the widget's top edge from x 10, 11 apart (their segments 3 apart);
// vertical tabs (crafting's categories) on its left edge from y 36, 10 apart.
void InventoryWidget::setTabNodes(const std::list<plasma::Node *> &tabNodes)
{
    m_tabNodes = tabNodes;
    std::list<plasma::Node *> oldTabs;
    for (std::list<plasma::Node *>::iterator it = m_node->m_children.begin(); it != m_node->m_children.end(); ++it) {
        if (*it != m_upButton && *it != m_downButton && *it != m_selectionFrame && *it != m_scrollButton)
            oldTabs.push_back(*it);
    }
    for (std::list<plasma::Node *>::iterator it = oldTabs.begin(); it != oldTabs.end(); ++it)
        m_engine->deleteNode(*it);
    for (std::list<plasma::Node *>::const_iterator it = tabNodes.begin(); it != tabNodes.end(); ++it) {
        m_node->addChild(*it);
        (*it)->m_widget->connect(plasma::WIDGET_EVENT_POINTER_PRESSED, this, &InventoryWidget::selectHoveredTab, true,
                                 true);
    }
    placeTabs();
}

// The tab icons at the menus' scale, along the top edge (or the left edge) as setTabNodes says.
void InventoryWidget::placeTabs()
{
    const float k = UiScale();
    const bool alpha=ui_style::vanilla();
    float x = (alpha ? 4.f : 10.f) * k;
    float y = 36.f * k;
    for (plasma::Node *tab : m_tabNodes) {
        skin::fitLeaf(tab);
        plasma::Widget *widget = tab->m_widget;
        if (m_verticalTabs) {
            widget->moveTo(-widget->viewWidth() - 7.0f * k, y, true);
            y += widget->getViewHeight() + 10.0f * k;
        } else {
            widget->moveTo(x, -widget->getViewHeight() - (alpha?3.f:7.f) * k, true);
            x += widget->viewWidth() + (alpha?2.f:11.f) * k;
        }
    }
}

void InventoryWidget::updateRows()
{
    if (m_inventory) {
        refreshSections();
        int columns = gridColumns();
        int rows = gridRows();
        m_scrollRows.resize(m_inventory->m_inventoryTabs.size(), 0);
        if (!m_inventory->m_inventoryTabs.empty() &&
            m_tabIndex < static_cast<int>(m_inventory->m_inventoryTabs.size())) {
            const int count = shownCount();
            if (count <= 0) {
                m_rowCount = 0;
                m_scrollRows[m_tabIndex] = 0;
            } else {
                m_rowCount = static_cast<int>((count - 1) / columns - rows + 2);
                if (m_rowCount < 1)
                    m_rowCount = 1;
                if (m_scrollRows[m_tabIndex] > m_rowCount - 1)
                    m_scrollRows[m_tabIndex] = m_rowCount - 1;
            }
        } else {
            m_rowCount = 1;
        }
    }
}

// The thumb is 28 pixels from the right edge, on the track between the arrows; the arrows and
// the thumb show only while the list scrolls.
void InventoryWidget::updateScrollButton()
{
    if (m_inventory) {
        viewWidth();
        if (m_scrollButton && m_rowCount && !m_scrollRows.empty()) {
            const float k = UiScale();
            const int trackTop = static_cast<int>(m_trackTop * k);
            int trackHeight = static_cast<int>(getViewHeight() - (m_trackTop + m_trackBottom) * k);
            int buttonHeight = trackHeight / m_rowCount;
            if (m_rowCount > 1) {
                plasma::Widget *widget = m_scrollButton->m_widget;
                widget->setViewRect(viewWidth() - 28.0f * k,
                                    m_scrollRows[m_tabIndex] * (trackHeight - buttonHeight) / (m_rowCount - 1) +
                                        trackTop,
                                    widget->viewWidth(), buttonHeight, true);
            } else {
                plasma::Widget *widget = m_scrollButton->m_widget;
                widget->setViewRect(viewWidth() - 28.0f * k, (float)trackTop, widget->viewWidth(), buttonHeight, true);
            }
        }
        const bool scrolls = m_rowCount > 1;
        if (m_upButton)
            m_upButton->setVisible(scrolls);
        if (m_downButton)
            m_downButton->setVisible(scrolls);
        if (m_scrollButton)
            m_scrollButton->setVisible(scrolls);
    }
}

void InventoryWidget::updateSelection(bool select)
{
    if (m_inventory) {
        if (select) {
            if (m_hoveredCell[1] < 0)
                return;
            m_selectedCell = m_hoveredCell;
            m_game->playSound(SoundMenuSelect);
        }
        if (m_selectionFrame) {
            if (m_tabIndex < 0 || m_tabIndex >= static_cast<int>(m_scrollRows.size())) {
                m_selectionFrame->setVisible(false);
                return;
            }
            int columns = gridColumns();
            int rows = gridRows();
            int first = columns * m_scrollRows[m_tabIndex];
            int item = m_selectedCell[1];
            if (item < 0 || item < first || item >= first + columns * rows || m_selectedCell[0] != m_tabIndex) {
                m_selectionFrame->setVisible(false);
            } else {
                m_selectionFrame->setVisible(true);
                m_selectionFrame->m_widget->moveTo((m_selectedCell[1] - columns * m_scrollRows[m_tabIndex]) % columns *
                                                           (m_cellWidth + CellGap()) +
                                                       GridLeft(),
                                                   (m_selectedCell[1] - columns * m_scrollRows[m_tabIndex]) / columns *
                                                           (m_cellHeight + CellGap()) +
                                                       GridTop(),
                                                   true);
            }
        }
    }
}
}
