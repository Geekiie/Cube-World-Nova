// BlueprintPreviewWidget displays a crafting formula and its requirements.
#include "cube/widgets/BlueprintPreviewWidget.h"
#include "cube/GearLevel.h"
#include "cube/DefaultBlocks.h"
#include "cube/FieldBench.h"
#include "cube/WollayCrafting.h"
#include "cube/Creature.h"
#include "cube/CubeShader.h"
#include "cube/GameController.h"
#include "cube/NovaSkin.h"
#include "cube/WorldBlocks.h"
#include "cube/Sprite.h"
#include "cube/SpriteIds.h"
#include "cube/Zone.h"
#include "plasma/Display.h"
#include "plasma/Engine.h"
#include "plasma/FontEngine.h"
#include "plasma/Font.h"
#include "plasma/Node.h"
#include "plasma/Transformation.h"
#include <algorithm>
#include <math.h>
#include <sstream>
namespace cube {
// The result's and the ingredients' presentation (anonymous: this file's own).
namespace {
enum {
    ResultTilt = -120
}; // degrees about x

// The detail's regions in pixels: the showcase under the header (130 high, 80 on a short
// detail), then the name, the type line, the ingredients' section and tiles.
// 2.2.8: in screen pixels at the menus' scale.
float showcaseHeight(float height)
{
    const float k = skin::state().scale;
    return (height >= 400.f * k ? 130.f : 80.f) * k;
}

const wchar_t *kindOf(const Item &item)
{
    switch (item.category) {
    case ItemCategoryWeapon: return item.isTwoHanded() ? L"Two-handed weapon" : L"Weapon";
    case ItemCategoryChest: return L"Chest armor";
    case ItemCategoryHands: return L"Gloves";
    case ItemCategoryFeet: return L"Boots";
    case ItemCategoryShoulder: return L"Shoulder armor";
    case ItemCategoryNeck: return L"Amulet";
    case ItemCategoryRing: return L"Ring";
    case ItemCategoryHeadgear: return L"Headgear";
    case ItemCategoryLamp: return L"Light";
    case ItemCategoryConsumable: return L"Consumable";
    case ItemCategoryMaterial: return L"Material";
    case ItemCategoryPetFood: return L"Pet food";
    default: return L"Item";
    }
}
}

BlueprintPreviewWidget::BlueprintPreviewWidget(plasma::Engine *engine, plasma::Node *node, GameController *game,
                                               plasma::Node *itemShadow, plasma::Node *craftButton,
                                               plasma::Node *craftBar)
    : Widget(engine, node),
      m_resultItemRotation(ResultTilt, 0.0f, 0.0f),
      m_game(game),
      m_itemShadow(itemShadow),
      m_craftButton(craftButton),
      m_craftBar(craftBar),
      m_craftProgressFill(0),
      m_hoveredIngredientIndex(-1),
      m_craftButtonHovered(false)
{
    if (m_craftButton)
        m_craftButton->setParent(node);
    if (m_craftBar) {
        m_craftBar->setParent(node);
        m_craftProgressFill = m_craftBar->findNode(L"bar");
    }
}

// The recipe's detail (2.2.6), the right half of the crafting page: under the header ("Recipe",
// the skin's) a showcase well with the result turning (larger under the pointer; an unknown
// item's sprite while the formula is not known); the result's name (12 px, in its colour) and
// its type line; INGREDIENTS: a tile for each, two to a row, with its icon, how many the player
// holds of how many it needs (green when enough, red otherwise) and its name; at the foot the
// workstation the formula needs when none is near (red), and the craft button at the bottom
// right with its hint ("Hold to craft", or what is missing): cyan under the pointer when crafting
// is possible, green otherwise, white when something is missing. The craft bar fills beside the
// button while crafting. Without a chosen recipe, a line asking for one. The previews'
// projection is a perspective of 45 degrees (focal 1 / tan(pi / 8)) with depth terms 1.0001 and
// -0.10001, shifted to the item's place; the light (0.7, 0.5, -1) with back and ambient colours
// (0.2, 0.2, 0.4) and 0.4, the material 0.9 opaque. The wet ground under the player is sampled a
// tenth of a block below its feet.
void BlueprintPreviewWidget::draw()
{
    skin::useEngine(m_engine);
    const float k = skin::state().scale;
    const float width = viewWidth(), height = getViewHeight();
    const bool alpha = ui_style::vanilla();
    const float show = alpha ? (m_formula.ingredients.size()>7 ? 80.f : 120.f)*k : showcaseHeight(height);
    const skin::Rect showcase=alpha ? skin::Rect{(width-show)*.5f,50.f*k,show,show}
                                    : skin::Rect{14.f * k, 40.f * k, width - 28.f * k, show};
    m_hoveredIngredientIndex = -1;
    m_hoveredItem.category = ItemCategoryNone;
    if (m_formula.result.category == ItemCategoryNone) {
        if (!alpha) skin::rounded(showcase, skin::kr(4), skin::rgba(.035f, .040f, .058f, .75f), skin::rgba(.075f, .085f, .115f, .75f));
        if (!alpha) skin::outline(showcase, skin::kr(4), skin::rgba(.50f, .58f, .70f, .50f));
        skin::text(L"Choose a recipe from the list", width * .5f, showcase.b() + 30.f * k, 10.f, skin::pal::muted, 1, false, 2.f);
        skin::flush(false);
        if (m_craftButton)
            m_craftButton->findNode(L"frame")->display()->setFillColor(plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f));
        m_craftButtonHovered = false;
        if (m_craftBar)
            m_craftBar->setVisible(false); // patch 712: the bar is drawn below, never by the old nodes
        return;
    }
    // The book has already selected a discovered recipe. Its output can have been
    // scaled to the crafter's level, so it need not equal the stored base pattern.
    const bool known = !m_formula.ingredients.empty() && m_formula.result.category != ItemCategoryNone &&
                       m_formula.result.level <= m_game->m_player->m_entityData.level;
    Sprite *sprite = m_game->m_world.m_spriteManager.itemSprite(&m_formula.result);
    if (!known)
        sprite = m_game->m_world.m_spriteManager.sprite(SpriteUnknown);
    if (!sprite)
        return;
    const plasma::Vector<2, float> position = getContentPosition();
    const plasma::Vector<2, float> pointer = getPointerOffset();

    // The showcase well and the ingredient tiles under the models.
    const int count = known ? (int)m_formula.ingredients.size() : 0;
    const float tileTop = showcase.b() + 64.f * k;
    const float tileWidth = (width - 36.f * k) * .5f;
    const float footTop = height - 64.f * k;
    const int tileRows = (count + 1) / 2;
    const float pitch = tileRows > 0 ? (std::min)(46.f * k, (footTop - tileTop) / float(tileRows)) : 46.f * k;
    const float tileHeight = alpha ? 40.f*k : (std::max)(30.f * k, pitch - 6.f * k);
    // Alpha uses a single 45 px ingredient strip. Share coordinates for
    // hovering, drawing and quantities. Leave room for a second row on long recipes.
    auto ingredient = [&](int i) {
        if (alpha) return skin::Rect{(20.f+45.f*(i%7))*k,height-(136.f+60.f*((count-1)/7-i/7))*k,tileHeight,tileHeight};
        return skin::Rect{14.f*k+(i%2)*(tileWidth+8.f*k),tileTop+(i/2)*pitch,tileWidth,tileHeight};
    };
    if (!alpha) skin::rounded(showcase, skin::kr(4), skin::rgba(.035f, .040f, .058f, .75f), skin::rgba(.075f, .085f, .115f, .75f));
    if (!alpha) skin::outline(showcase, skin::kr(4), skin::rgba(.50f, .58f, .70f, .50f));
    for (int i = 0; i < count; i++) {
        const auto tile = ingredient(i);
        const bool over = pointer[0] >= tile.x && pointer[0] < tile.r() && pointer[1] >= tile.y && pointer[1] < tile.b();
        if (!alpha) skin::rounded(tile, skin::kr(3), over ? skin::rgba(.86f, .97f, 1.f) : skin::rgba(.30f, .35f, .45f, .9f));
        if (!alpha) skin::rounded(skin::inset(tile, float(skin::kr(1.5f))), skin::kr(2), skin::rgba(.135f, .155f, .205f, .94f),
                      skin::rgba(.105f, .120f, .160f, .94f));
        if (over) {
            m_hoveredIngredientIndex = i;
            m_hoveredItem = m_formula.ingredients[i].item;
        }
        if (!alpha) skin::well(skin::Rect{tile.x, tile.y, tile.h, tile.h}, over, -1, false);
    }
    skin::flush(false);

    m_game->m_device->SetRenderState(D3DRS_ZENABLE, TRUE);
    plasma::Vector<4, float> lightPositions[16];
    plasma::Vector<3, float> lightColors[16];
    for (int i = 0; i < 16; i++) {
        lightPositions[i] = plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f);
        lightColors[i] = plasma::Vector<3, float>(0.0f, 0.0f, 0.0f);
    }
    m_game->m_shader->apply();
    m_game->m_shader->setPointLights(lightPositions, lightColors);
    m_game->m_shader->setMaterialColor(plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 0.9f));
    m_game->m_shader->setLight(
        plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f), plasma::Vector<4, float>(0.2f, 0.2f, 0.4f, 1.0f),
        plasma::Vector<3, float>(0.7f, 0.5f, -1.0f).normalized(), plasma::Vector<4, float>(0.4f, 0.4f, 0.4f, 1.0f));

    // The result in the showcase, scaled to its largest side (0.07 of it, 0.05 on a short detail).
    float itemX = position[0] + showcase.cx();
    float itemY = position[1] + showcase.cy();
    int size = std::max(sprite->sizeX(), std::max(sprite->sizeY(), sprite->sizeZ()));
    float scale = (alpha ? .06f * show/(120.f*k) : show >= 130.f * k ? 0.07f : 0.05f) * k / size;
    plasma::Matrix<float> view;
    view.identity();
    m_resultItemRotation[2] += m_engine->getFrameTime() * 0.02f;
    if (pointer[0] >= showcase.x && pointer[0] < showcase.r() && pointer[1] >= showcase.y && pointer[1] < showcase.b()) {
        m_hoveredItem = m_formula.result;
        scale *= alpha ? 1.5f : 1.25f;
    }
    plasma::Matrix<float> model;
    model.identity();
    model.translate(0.0f, 0.0f, 1.0f);
    model.rotateX(m_resultItemRotation[0]);
    model.rotateY(m_resultItemRotation[1]);
    model.rotateZ(m_resultItemRotation[2]);
    model.scale(scale, scale, scale);
    model.translate(sprite->sizeX() * -0.5f, sprite->sizeY() * -0.5f, sprite->sizeZ() * -0.5f);
    float focal = 1.0f / tan(0.39269909f);
    plasma::Matrix<float> projection;
    for (int i = 0; i < 16; i++)
        projection.m_elements[i] = 0.0f;
    projection.m_elements[0] = -(focal / ((float)m_engine->viewportWidth() / (float)m_engine->viewportHeight()));
    projection.m_elements[5] = focal;
    projection.m_elements[10] = 1.0001f;
    projection.m_elements[11] = 1.0f;
    projection.m_elements[14] = -0.10001f;
    plasma::Matrix<float> placement;
    placement.identity();
    placement.translate((itemX - m_engine->viewportWidth() * 0.5f) / m_engine->viewportWidth() * 2.0f,
                        (itemY - m_engine->viewportHeight() * 0.5f) / m_engine->viewportHeight() * -2.0f, 0.0f);
    projection = placement * projection;
    m_game->m_shader->setMatrices(model, view, projection);
    sprite->draw();

    // The ingredients' icons in their tiles.
    for (int i = 0; i < count; i++) {
        const float tx = ingredient(i).x, ty = ingredient(i).y;
        const float iconScale = (m_hoveredIngredientIndex == i ? 0.032f : 0.025f) * k;
        m_game->m_shader->setMaterialColor(plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f));
        m_game->drawItem(position[0] + tx + tileHeight * .5f, position[1] + ty + tileHeight * .5f, m_game->m_previewRotation,
                         iconScale, &m_formula.ingredients[i].item, 0.0f);
    }
    m_game->m_device->SetRenderState(D3DRS_ZENABLE, FALSE);

    // The name and the type line.
    bool missingIngredients = m_formula.ingredients.empty();
    const float nameY = alpha ? 30.f*k : showcase.b() + 22.f * k;
    if (known) {
        std::wstringstream text;
        text << m_game->m_world.createItemName(m_formula.result);
        text << gear_level::tag(m_formula.result);
        const auto ink = m_formula.result.textColor();
        float nameSize = 12.f;
        const float nameWidth = skin::textWidth(text.str(), nameSize);
        if (nameWidth > width - 28.f * k && nameWidth > 0.f)
            nameSize = (std::max)(8.f, nameSize * (width - 28.f * k) / nameWidth);
        skin::text(text.str(), width * .5f, nameY, nameSize, alpha?skin::rgba(1,1,1):skin::rgba(ink[0], ink[1], ink[2], 1.f), 1, false, alpha?3.f:2.f);
        std::wstring type = std::wstring(m_formula.result.rarity > ItemRarityWhite ? skin::rarityName(m_formula.result.rarity) : L"") +
                            (m_formula.result.rarity > ItemRarityWhite ? L" " : L"") + kindOf(m_formula.result);
        if(wollay::measuredMaterial(m_formula.result) && m_formula.result.level>1)
            type+=L"   Makes "+std::to_wstring(m_formula.result.level);
        if (!alpha || wollay::measuredMaterial(m_formula.result)) skin::text(type, width * .5f, nameY + 16.f * k, 9.f, skin::pal::muted, 1, false, 2.f);
        if (!alpha) skin::section(L"INGREDIENTS", 14.f * k, tileTop - 10.f * k, width - 28.f * k, false);

        // How many of each ingredient the player holds of how many the formula needs, and its name.
        for (int i = 0; i < count; i++) {
            const float tx = ingredient(i).x, ty = ingredient(i).y;
            int needed = m_formula.ingredients[i].quantity;
            const int held=wollay::unitsInBag(m_game->m_player->m_inventory,m_formula.ingredients[i].item);
            if (held < needed)
                missingIngredients = true;
            std::wstringstream amount;
            amount << held << L" / " << needed;
            if (alpha) {
                const std::wstring label=std::to_wstring(held)+L"/"+std::to_wstring(needed);
                const float size=skin::fitSize(label,10.f,tileHeight+3.f*k);
                skin::text(label,tx+tileHeight,ty+53.f*k,size,held<needed?skin::rgba(1,1,1):skin::rgba(.25f,1,.25f),2,false,2.f);
                continue;
            }
            skin::text(amount.str(), tx + tileWidth - 8.f * k, ty + 15.f * k, 11.f, held < needed ? skin::pal::bad : skin::pal::good,
                       2, false, 2.f);
            std::wstring name = m_game->m_world.createItemName(m_formula.ingredients[i].item);
            const float room = tileWidth - tileHeight - 12.f * k;
            float nameSize = 8.f;
            const float nameWidth = skin::textWidth(name, nameSize);
            if (nameWidth > room && nameWidth > 0.f)
                nameSize = (std::max)(6.f, nameSize * room / nameWidth);
            skin::text(name, tx + tileWidth - 8.f * k, ty + tileHeight - 6.f * k, nameSize, skin::pal::ink, 2, false, 2.f);
        }
    } else {
        skin::text(L"Unknown", width * .5f, nameY, 13.f, skin::rgba(1.f, 1.f, 1.f), 1, false, 2.f);
        skin::text(L"This recipe has not been learnt", width * .5f, nameY + 17.f * k, 9.f, skin::pal::muted, 1, false, 2.f);
    }

    const bool missingWorkstation=!fieldcraft::atWork(m_game->m_world,*m_game->m_player,m_formula);
    const wchar_t *station=nullptr;
    switch(m_formula.workstationRequired) {
    case WorkstationWater:station=L"Requires reachable water";break;
    case WorkstationSpinningWheel:station=L"Requires Spinning Wheel";break;
    case WorkstationLoom:station=L"Requires Loom";break;
    case WorkstationFurnace:station=L"Requires Furnace";break;
    case WorkstationAnvil:station=L"Requires Anvil";break;
    case WorkstationSaw:station=L"Requires Saw";break;
    case WorkstationWorkbench:station=L"Requires Workbench";break;
    case WorkstationCampfire:station=L"Requires Campfire";break;
    default:break;
    }
    // The foot: the craft button's hint beside it while not crafting.
    const bool crafting = m_game->m_craftingProgress >= 0.0f;
    if (m_craftButton && !crafting) {
        const float buttonWidth = m_craftButton->widget()->viewWidth();
        const float hintX = width - buttonWidth - 34.f * k;
        const float hintY = height - 20.f * k - m_craftButton->widget()->getViewHeight() * .5f + 4.f * k;
        if (missingWorkstation && station)
            skin::text(station, hintX, hintY, 10.f, skin::pal::bad, 2, false, 2.f);
        else if (!known)
            skin::text(L"Not learnt", hintX, hintY, 10.f, skin::pal::muted, 2, false, 2.f);
        else if (missingIngredients)
            skin::text(L"Missing ingredients", hintX, hintY, 10.f, skin::pal::bad, 2, false, 2.f);
        else
            skin::text(L"Hold to craft", hintX, hintY, 10.f, skin::pal::ink, 2, false, 2.f);
    }
    // Patch 712 (the player: "The loading bar for crafting doesn't properly fill the bar, it's offset"): the old
    // skin's bar was a frame node and a fill node that the menu scale moved apart. The bar is drawn here in
    // one piece: a dark track beside the craft button and a gold fill that reaches its end exactly at 100 %.
    if (m_craftButton && crafting) {
        const float buttonWidth = m_craftButton->widget()->viewWidth(), buttonHeight = m_craftButton->widget()->getViewHeight();
        const float trackHeight = (std::max)(10.f * k, buttonHeight * .5f);
        const skin::Rect track{20.f * k, height - 20.f * k - buttonHeight * .5f - trackHeight * .5f,
                               width - buttonWidth - 50.f * k, trackHeight};
        const float done = (std::min)(1.f, (std::max)(0.f, m_game->m_craftingProgress));
        const float edge = float(skin::kr(2));
        skin::rounded(track, skin::kr(3), skin::rgba(.035f, .040f, .058f, .90f), skin::rgba(.075f, .085f, .115f, .90f));
        if (done > 0.f)
            skin::rounded(track.x + edge, track.y + edge, (track.w - 2.f * edge) * done, track.h - 2.f * edge, skin::kr(2),
                          skin::rgba(.99f, .84f, .40f), skin::rgba(.86f, .60f, .20f));
        skin::outline(track, skin::kr(3), skin::rgba(.50f, .58f, .70f, .70f));
    }
    skin::flush(false);

    // The craft button; the progress bar shows while crafting.
    if (m_craftButton) {
        if (!missingWorkstation && !missingIngredients && known) {
            if (m_craftButton->widget()->isPointerOver()) {
                m_craftButton->findNode(L"frame")->display()->setFillColor(
                    plasma::Vector<4, float>(0.0f, 1.0f, 1.0f, 1.0f));
                m_craftButtonHovered = true;
            } else {
                m_craftButton->findNode(L"frame")->display()->setFillColor(
                    plasma::Vector<4, float>(0.0f, 1.0f, 0.0f, 1.0f));
                m_craftButtonHovered = false;
            }
        } else {
            m_craftButton->findNode(L"frame")->display()->setFillColor(
                plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f));
            m_craftButtonHovered = false;
        }
    }
    if (m_craftBar)
        m_craftBar->setVisible(false); // patch 712: drawn above
}

// In pixels: the item shadow under the showcase's middle, the craft button 20 from the bottom
// right, the bar beside it (20 in, 10 apart).
void BlueprintPreviewWidget::resized()
{
    const float k = skin::state().scale;
    if (m_itemShadow) {
        if (m_itemShadow->m_parent != m_node->m_parent)
            m_node->m_parent->insertChild(m_itemShadow, m_node);
        skin::fitLeaf(m_itemShadow);
        plasma::Widget *widget = m_itemShadow->m_widget;
        const float show = ui_style::vanilla() ? 130.f*k : showcaseHeight(getViewHeight());
        widget->moveTo((viewWidth() - widget->viewWidth()) * 0.5f, 40.0f * k + show - widget->getViewHeight() - 6.0f * k, true);
    }
    if (m_craftButton) {
        skin::fitLeaf(m_craftButton);
        plasma::Widget *widget = m_craftButton->m_widget;
        widget->moveTo(viewWidth() - widget->viewWidth() - 20.0f * k, getViewHeight() - widget->getViewHeight() - 20.0f * k,
                       true);
    }
    if (m_craftBar && m_craftButton) {
        plasma::Widget *button = m_craftButton->m_widget;
        plasma::Widget *bar = m_craftBar->m_widget;
        bar->setViewRect(20.0f * k, getViewHeight() - button->getViewHeight() - 20.0f * k,
                         viewWidth() - button->viewWidth() - 50.0f * k, button->getViewHeight(), true);
    }
}

// The fill leaves 4 pixels at either end of the bar.
void BlueprintPreviewWidget::setProgress(float progress)
{
    if (m_craftProgressFill) {
        if (progress < 0.0f)
            progress = 0.0f;
        m_craftProgressFill->m_transformation->getDeformation().identity();
        plasma::Widget *bar = m_craftBar->m_widget;
        plasma::Widget *fill = m_craftProgressFill->m_widget;
        plasma::Matrix<float> &deformation = m_craftProgressFill->m_transformation->getDeformation();
        deformation.scale((bar->viewWidth() - 8.0f) * progress / fill->getContentWidth(), 1.0f);
        m_craftProgressFill->m_transformation->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
    }
}
}
