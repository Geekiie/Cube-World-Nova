// AdaptionWidget shows equipment adaptation controls.
#include "cube/DefaultBlocks.h"
#include "cube/widgets/AdaptionWidget.h"
#include "cube/GameController.h"
#include "cube/CustomizationBench.h"
#include "cube/Creature.h"
#include "plasma/Node.h"
#include "plasma/Transformation.h"
#include "plasma/Display.h"
#include "plasma/FontEngine.h"
#include "plasma/Font.h"
#include "plasma/Engine.h"
#include "cube/Sprite.h"
#include "cube/CubeShader.h"
#include "cube/NovaSkin.h"
#include <sstream>
namespace cube {

AdaptionWidget::AdaptionWidget(plasma::Engine *engine, plasma::Node *node, GameController *game,
                               plasma::Node *itemFrame, plasma::Node *rightArrow)
    : Widget(engine, node),
      m_game(game),
      m_itemFrame(itemFrame),
      m_rightArrow(rightArrow)
{
    if (m_itemFrame) {
        m_itemFrame = m_itemFrame->instance(node);
        m_itemFrame->setTransformation(m_itemFrame->m_transformation->clone());
        m_itemFrame->setDisplay(m_itemFrame->m_display->clone());
    }
    if (m_rightArrow) {
        m_rightArrow = m_rightArrow->instance(node);
        m_rightArrow->setTransformation(m_rightArrow->m_transformation->clone());
        m_rightArrow->setDisplay(m_rightArrow->m_display->clone());
    }
}

// The action buttons' hit strips occupy the bottom thirty pixels.
bool AdaptionWidget::isPointerOverGoodbye()
{
    plasma::Vector<2, float> pointer = getPointerOffset();
    return pointer[1] > getContentHeight() - 30.0f && pointer[1] < getContentHeight() &&
           pointer[0] > getContentWidth() * 0.5f && pointer[0] < getContentWidth();
}

bool AdaptionWidget::isPointerOverUpgrade()
{
    if (!getItem())
        return false;
    plasma::Vector<2, float> pointer = getPointerOffset();
    return pointer[1] > getContentHeight() - 30.0f && pointer[1] < getContentHeight() &&
           pointer[0] < getContentWidth() * 0.5f && pointer[0] > 0.0f;
}

// In pixels: the item frame centred at y 50, the arrow 10 left of the centre at y 230.
void AdaptionWidget::resized()
{
    if (m_itemFrame) {
        plasma::Widget *widget = m_itemFrame->m_widget;
        widget->moveTo((getContentWidth() - widget->viewWidth()) * 0.5f, 50.0f, true);
    }
    if (m_rightArrow) {
        plasma::Widget *widget = m_rightArrow->m_widget;
        widget->moveTo(getContentWidth() * 0.5f - 10.0f, 230.0f, true);
    }
}
}

namespace cube {
void AdaptionWidget::offer(int tab,int index,Item *worn)
{
    m_piece={};
    if(m_game->m_player)m_piece.take(*m_game->m_player,tab,index,worn);
}
Item *AdaptionWidget::getItem()
{
    Item *piece=m_piece.resolve(m_game->m_player);
    return piece && bench::adaptable(*piece)?piece:nullptr;
}
bool AdaptionWidget::fit()
{
    Item *piece=getItem();auto *p=m_game->m_player;
    if(!piece || !bench::fit(*piece,p->m_entityData.level,p->m_inventory.m_platinumCoins))return false;
    m_piece.expected=*piece;return true;
}

// The item turning in the item frame with its description, the adapted item's description beside
// it, the Adapt and Goodbye buttons (cyan under the pointer; Adapt grey without an item) and the
// cost in platinum coins. Its layout is in pixels: the item at scale 0.06, its description at 15,
// 180 (300 wide), the adapted one 50 further right; the title at 15, 25 (12 high, stroke 3); Adapt
// and Goodbye at a third and two thirds of the width, 20 up from the bottom; the cost 50 up from
// the bottom, the amount at 220 (10 high, stroke 2.5) and its label at 15 (stroke 2); colours RGBA
// (grey 0.7 without an item, cyan under the pointer, platinum purple).
void AdaptionWidget::draw()
{
    Item *item = getItem();
    if (item) {
        plasma::Vector<2, float> pivot = m_node->m_matrix * m_node->transformation()->m_pivot.value();
        if (m_game->m_world.m_spriteManager.itemSprite(item)) {
            m_game->m_device->SetRenderState(D3DRS_ZENABLE, TRUE);
            plasma::Vector<4, float> lightPositions[PointLightSourceCount];
            plasma::Vector<3, float> lightColors[PointLightSourceCount];
            for (int i = 0; i < PointLightSourceCount; i++) {
                lightPositions[i] = plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f);
                lightColors[i] = plasma::Vector<3, float>(0.0f, 0.0f, 0.0f);
            }
            m_game->m_shader->apply();
            m_game->m_shader->setPointLights(lightPositions, lightColors);
            m_game->m_shader->setMaterialColor(plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f));
            m_game->drawItem(
                pivot[0] + m_itemFrame->widget()->getViewPosition()[0] + m_itemFrame->widget()->viewWidth() * 0.5f,
                pivot[1] + m_itemFrame->widget()->getViewPosition()[1] + m_itemFrame->widget()->getViewHeight() * 0.5f,
                m_game->m_previewRotation, 0.06f, item, 0.0f);
        }
        m_game->m_device->SetRenderState(D3DRS_ZENABLE, FALSE);
        m_game->writeItemInfo(item, 15, 180, 1.0f, 300, true, false, false);
        Item adapted = *item;
        if(!bench::adaptRefusal(*item,m_game->m_player->m_entityData.level))adapted.level = short(m_game->m_player->m_entityData.level);
        m_game->writeItemInfo(&adapted, (int)(getContentWidth() * 0.5f + 50.0f), 180, 1.0f, 300, false, false, false);
        m_rightArrow->setVisible(true);
    } else {
        m_rightArrow->setVisible(false);
    }

    // 2.2.15: Nova's slate skin (the panel keeps Alpha's size and hit strips, so the skin draws
    // at 1x here): the title, two buttons over the bottom strips (Adapt teal, dimmed without a
    // piece; Goodbye plain), and the cost in platinum above them.
    skin::useEngine(m_engine);
    skin::state().k = 1.f;
    const float w = getContentWidth(), h = getContentHeight();
    const int level=m_game->m_player?m_game->m_player->m_entityData.level:0;
    const wchar_t *why=item?bench::adaptRefusal(*item,level):nullptr;
    const int fee=item && !why?bench::adaptionCost(*item,level):0;
    const bool available=fee>0 && m_game->m_player && m_game->m_player->m_inventory.m_platinumCoins>=fee;
    const bool upgrade = available && isPointerOverUpgrade(), goodbye = isPointerOverGoodbye();
    skin::button(skin::Rect{8.f, h - 28.f, w * .5f - 12.f, 24.f}, upgrade, false, available);
    skin::button(skin::Rect{w * .5f + 4.f, h - 28.f, w * .5f - 12.f, 24.f}, goodbye, false, false);
    skin::flush(false);
    skin::text(L"Adaption", 15.f, 25.f, 12.f, skin::pal::ink, 0, false, 2.f);
    skin::text(L"Adapt", w * .25f - 2.f, h - 12.f, 11.f,
               !available ? skin::alpha(skin::pal::muted, .55f) : upgrade ? skin::rgba(.85f, .96f, 1.f) : skin::pal::ink, 1, false, 2.f);
    skin::text(L"Goodbye", w * .75f, h - 12.f, 11.f, goodbye ? skin::rgba(.85f, .96f, 1.f) : skin::pal::ink, 1, false, 2.f);
    skin::section(L"COST", 15.f, h - 46.f, 60.f, false);
    if(item) {
        const std::wstring price=why?std::wstring(why):std::to_wstring(fee)+L" platinum";
        skin::text(price,w-12.f,h-46.f,why?8.f:10.f,available?skin::pal::ink:skin::pal::muted,2,false,2.f);
    }
    skin::state().k = skin::state().scale;
}
}
